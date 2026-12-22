# The voices' sine, our own (branch sound/own-sine, 2026-12-09)

`sy_sine()` in `firmware/src/arcave/ac_synth.h` is new: a fifth-order polynomial on the quarter wave, written fresh.
The row "The voices' sine ... after `dinghy.c`" is gone from `LICENSING.md`. Nothing else in the firmware changed.
Not merged, not pushed: Ben listens first (the film below) and reads the load on his FM-1.

## The routine as written

```c
static inline int32_t sy_sine(uint32_t ph)
{
    uint32_t q = ph >> 30, t = (ph >> 15) & 0x7FFFu, x2, u, v, y;
    if (q & 1u) t = 32768u - t;
    x2 = (t * t + 8192u) >> 14;                  /* x^2, Q16 */
    u = 42083u - ((x2 * 4714u) >> 16);           /* b - x^2 c */
    v = 102909u - ((x2 * u) >> 16);              /* a - x^2 (b - x^2 c) */
    y = (t * v + 32768u) >> 16;
    if (y > 32767u) y = 32767u;
    return q & 2u ? -(int32_t)y : (int32_t)y;
}
```

sin(pi/2 x) ~= x (a - x^2 (b - x^2 c)), x = t / 32768, a, b, c in Q16. The textbook a = pi/2, b = pi - 5/2,
c = pi/2 - 3/2 (102944, 42047, 4640) give exactly 1 with no slope at the top but are out by up to 13 in 32767. The
values used, 102909 / 42083 / 4714, came from a brute-force search over all 32769 inputs of the quarter, every rounding
choice and two precisions of x^2 (`sine_search.c`; 1.36 million candidates within 6 LSB): the lowest largest error,
2.79 LSB on the grid (1.53 RMS). Their slope at the top is a hair over 0, so the curve passes 32767 just before the
quarter and the `if` holds it there.

Callers checked: all treat the result as about +-32767 (`(sy_sine(x) + 32768) * k >> 16`, `32768 - sy_sine(..)`,
`c * sy_sine(..) >> 15`, FM's `* tk2` as a phase). The new one never reaches +-32768 (the old one did).

### Where it differs from the brief, and why

- **c.** The brief says c = pi/2 - 1; then a - b + c = 1.5, not 1. The value that gives 1 at the top, and matches the
  brief's own C ~ 2320 (Q15), is c = pi/2 - 3/2. Used that.
- **Four multiplies, not three.** The polynomial as specified needs four (t*t, x^2*c, x^2*u, t*v; the brief's own
  sketch has these four); an odd fifth-order polynomial cannot be done in three. The old routine had three. I kept
  the method and counted the cost (section 3).
- **Q16, unsigned.** With everything in Q15, as sketched, no constants passed the first search (every rounding,
  A 51400-51560, B 20940-21110, C 2260-2380, error under 13.5): v in Q15 moves in steps big enough that y steps back.
  With A, B, C and x^2 in Q16 and unsigned products (t * v < 2^32) it is more accurate and costs nothing.
- **Monotonic within the quarter: not exactly.** None of the 1.36 million is: the fewest had 188 places where y steps
  back by one; the chosen one has 263, each exactly 1 LSB, all after 83 % of the quarter (t >= 27085), where the true
  sine climbs less than 0.4 LSB per step and the rounding of v decides. With y = t * v in 32 bits it cannot be had:
  near the top the true slope goes to 0 while v's rounding does not. These steps are part of the 1.5 LSB RMS error
  (about -87 dB). The old routine has none.
- **More phase bits:** not done. 16 bits of t in the last multiply would overflow (65536 * 65540 > 2^32) unless v
  loses a bit; the 17 phase bits cost at most 1.57 LSB at the zero crossing against the polynomial's 2.8, so the low
  note's THD+N would gain under 1 dB.
- Exact (checked at all 131072 points of the 17-bit grid): 0 at phase 0 and half a cycle, peak exactly +-32767, odd
  and mirror symmetry. (The old one: peak +-32768, odd symmetry off by one step on its 16-bit grid.)

## 2. The routine alone, old against new

`measure.c` + `analyse.py`; the old function compiled from a `git archive` copy of bb46efc, called as a black box.
One cycle at 2^20 phases against 32767 sin of the exact phase; low note: 27.5 Hz at 44.1 kHz, 2^20 samples.

| routine | peak | max error (LSB) | RMS error (LSB) | THD, one cycle (dB) | largest harmonic (dB) | low note THD+N (dB) |
|---|---|---|---|---|---|---|
| old | +32768 / -32768 | 40.44 | 19.91 | -62.2 | -63.5 (harmonic 5) | -62.2 |
| new | +32767 / -32767 | 4.06 | 1.63 | -83.4 | -84.8 (harmonic 5) | -82.9 |

(4.06 includes the phase's truncation to 17 bits; on the grid itself 2.79.) Old against new: largest difference
37 LSB, -61.8 dB against the signal (one cycle and low note alike). What changes in the sound is mostly the old
sine's own 3rd and 5th harmonics (about -63 dB) going away.

## 3. Cost on the FM-1

| | before (bb46efc) | after (17fb249) |
|---|---|---|
| image | 531,932 B | 532,636 B (+704 B) |
| free of 581,564 | 49,632 B | 48,928 B |
| RAM .data+.bss | 93,812 B | 93,812 B |
| sha256 fm-arcave.bin | 35fcc4f95bddd229782787b46165bf9bfaca2af8cd614a2459f4ceed413e1bb2 | cc4bb262cf7261faee80c27546a028e69d94e479c8985acfd2e0e57ca2bb6d78 |

One call inline in a loop (`*o++ = sy_sine(ph); ph += inc;`, the build's flags -Os, inline threshold 35, the pi32v2
compiler in Docker):

| | instructions per sine | multiplies | branches | loop body | constants in registers |
|---|---|---|---|---|---|
| old | 15 | 3 | 0 | 42 B | 1 |
| new | 21 (two of them predicated moves) | 4 | 0 | 74 B | 4 |

In the image: the audio interrupt `fm1_alnk0_irq` (the voices) grows from 2,079 to 2,168 instructions and from 164 to
177 multiplies; `sy_efx_kind` (the EFFECTs' LFOs) from 977 to 1,016 and 76 to 81. Nothing else moved.

So each sine costs 6 more instructions and one more multiply, up to 22 voices, some twice (FM, RING), plus the
EFFECTs' LFOs; the four constants also take registers in the voice loop. **The real load is known only from a run on
an FM-1** (section 7).

## 4. The sound, old against new

`render.sh` plays the same scripts through the game on this computer (tests/host.c, built as tests/run_arcave.sh
builds it) from bb46efc and from this branch; `compare.py` compares sample for sample (runs are deterministic: two
old runs are byte-identical, so no alignment is needed).

| performance | length | signal (dBFS RMS) | new - old, whole run (dB re signal) | worst 100 ms (dB re signal), at | largest sample difference |
|---|---|---|---|---|---|
| roll (the opening roll's music) | 100.0 s | -26.6 | -58.6 | -50.3 at 7.4 s | 12 |
| jukebox (YOUR SONG in the cave) | 20.5 s | -27.2 | -60.2 | -48.3 at 7.3 s | 9 |
| geode (THE GEODE) | 70.0 s | -24.4 | -54.7 | -50.0 at 14.2 s | 80 |
| roots (ROOTS) | 79.0 s | -24.4 | -53.8 | -47.8 at 68.1 s | 99 |
| rack (MUSHROOM RACK) | 80.0 s | -24.2 | -54.9 | -50.2 at 37.1 s | 92 |
| seam (CRYSTAL SEAM) | 88.0 s | -24.5 | -54.6 | -49.3 at 38.7 s | 72 |
| allfour (ALL FOUR) | 22.5 s | -24.5 | -55.0 | -49.8 at 12.3 s | 76 |
| bloom (NIGHT BLOOM) | 31.0 s | -26.0 | -61.0 | -47.9 at 28.4 s | 14 |
| waves (W_FM ... held, HOLD=4) | 12.5 s | -27.0 | -60.3 | -48.3 at 7.3 s | 9 |

The largest: ROOTS, -47.8 dB at 68.1 s. Looked into before going on:

- Not a phase or scale slip: in each worst window a gain + time-shift fit explains 0-3 % of the difference.
- The jukebox, waves and NIGHT BLOOM worst windows are quiet passages (signal -48 to -50 dBFS): the difference there
  is -97 dBFS, half an LSB of the 16-bit output.
- The music room's larger figures come from **W_FOLD** (`x = sy_sine(ph) * (256 + tk0 * 8) >> 8`, then folded): it
  drives the sine up to 9 times before folding, magnifying any change in it. Proof on a scratch copy: with only
  W_FOLD's sine back to the old one, ROOTS goes to -61.8 dB over the run (-52.8 worst window, largest sample 12) and
  THE GEODE to -62.0 (-55.1). Putting the LFO sines (vibrato, EFFECTs, the hum) or FM's modulator back instead
  changed nothing.

## 5. Tests

Before (bb46efc, this worktree, unchanged):

```
-- 386 passed, 0 failed in 2360 s
all passed
```

After (17fb249):

```
-- 386 passed, 0 failed in 2065 s
all passed
```

**No golden value was changed.** The suite's sound tests check levels and characters within tolerances
(wave_test, efx_test, dishq_test, mothlevel, api2 ...) and rvoice_test hashes what the synth is *asked*, not its
output, so none moved past its limit. No test failed or flaked before or after.

Mutation check, on a copy (build/scratch-sine/mut, never the source): the last quarter's sign flipped (`q == 3`
returns +y). Of seven sound tests run on it, six fail: wave_test, efx_test, dishq_test, rvoice_test, mothlevel, api2
(e.g. "FAIL TAPE level 6232 (+7.6 dB against CRUSH)"); jumpnotes_test passes (it measures a jump note against
itself). The audio tests do notice a wrong sine.

All three targets build: the FM-1 image, the host tests (the suite), the browser build (`web/emu/build.sh`).

## 6. The film

`old-new-sine.mp4` (123 s, H.264 + AAC of the firmware's own sound): nine pairs, 6 s with the old sine then the same
6 s with the new, the game's picture under a band at the TOP saying OLD SINE or NEW SINE and what plays: the opening
roll's music, YOUR SONG at the jukebox in the cave, THE GEODE, ROOTS (around its largest difference), MUSHROOM RACK,
CRYSTAL SEAM, ALL FOUR, NIGHT BLOOM, the FM/RING/PD waves held on the title. The same stretches as WAV pairs in
`wav/NAME-old.wav` / `wav/NAME-new.wav`. Made by `film.sh` (render.sh, film.py, afconvert, `../dj-d2/make_mp4.swift`;
no ffmpeg); `segments.txt` says which stretches. `render.sh` makes the full runs again.

## 7. For Ben's FM-1

Package `build/fm-arcave-0.31-sine.fwsc` (`./build.sh --release 0.31-sine`: 612,234 B, identity FM-1_989, app
532,652 B), and the site with installer and emulator `build/site-sine` (`web/emu/build.sh 0.31-sine`,
`tools/mm_build.py`, `tools/make_site.py 0.31-sine build/fm-arcave-0.31-sine.fwsc build/site-sine`). To serve it
(port 8902 is not in .claude/launch.json):

```
python3 -m http.server 8902 -d "/Users/benjaminsamuels/Documents/GitHub/mystic-controller/TD-main-project/fm-1 arcave/FM-ARCAVE-sine/build/site-sine"
```

then http://localhost:8902/install/ in Chrome; read ALL FOUR's S against the earlier S 70/85 % with the same
instruments loaded (CASCADE + MOTHS) and the same playing.

## Not proven

- **The load on a real FM-1.** Only instruction counts: 6 more instructions and one more multiply per sine, four
  more constants in registers. Whether S moves from 70/85 %, and by how much, is known only from Ben's run.
- **How it sounds.** I cannot hear. Measured: the new sine is cleaner (-83 against -62 dB THD) and the game's sound
  moves by -54 to -61 dB over whole runs (most where W_FOLD magnifies it). Whether anyone can tell, and whether the old
  sine's slight grit was part of a sound Ben likes (the folded waves most), is for his ear.
- The search covered A 102860-102960, B 41990-42110, C 4560-4760 (Q16); the continuous optimum (about 102908 /
  42054 / 4683 for a float model) lies inside it, but a better integer set outside is not strictly excluded.

## Surprises

- The brief's c = pi/2 - 1 (pi/2 - 3/2 meant) and its three-multiply ceiling (the method needs four).
- Exact monotonicity is impossible for this form in 32-bit integers; the old, cruder routine is monotonic.
- The old sine reached +-32768, not +-32767.
- The textbook constants are far worse (13 LSB) than tuned ones (2.8 LSB): giving up the exact zero slope at the top
  buys almost five times the accuracy.
- W_FOLD multiplies any change in the sine by up to 9: the music room's figures are 7-8 dB above the routine's.

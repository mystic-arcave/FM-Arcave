# CRYSTAL SEAM, made gentler (2026-11-30)

Ben, after playing it: the seam "is a bit too harsh. Particularly the objects breaking under stress create a noise
sound that's unpleasant." **Nobody has heard the result yet**: every claim below is a measurement.

## What was harsh, and why

Each crystal that broke played its own sound and, under it, a crackle (`W_CRACK` at level 10000 for 420 ms, unfiltered;
a QUARTZ had the same crackle inside its break, `SK_CRACK`, beside a hi-hat noise band-passed at 8 kHz). `W_CRACK` is
random full-scale clicks. Their energy is small, but their **peaks were the loudest thing in the seam**: in the scripted
minute the noise waves alone peaked at -13.5 dBFS, 3.6 dB over the loudest tonal sample (-17.1), with 900 samples over
-18 dBFS from the noise against 18 from the tone. So each break opened with a burst of sharp clicks louder than the
crystal's own ring. Under it, a third of the minute's energy sat above 4 kHz: the break chime's top partial (up to note
120, 8 kHz), AMETHYST's strike partial (n + 55) and its FM bell at full brightness when met hard.

## What changed (`ac_room.h` `rm_seam`, `ac_seam.h` `sea_break`)

- **The crackle is now a breath** (`rsea_breath`): smooth noise, low-passed near 1 kHz, 120 ms, about 19 dB under the
  break over its first 200 ms and its peak 11-14 dB under the break's. Under a QUARTZ (inside `SK_CRACK`) the same
  breath, quieter. The click-noise is gone from the seam.
- **A QUARTZ's break**: its hi-hat tick darker (band at about 1.5 kHz, not 6.6 kHz) and shorter; its three-note chime
  still climbs but moves down an octave together while its top would be over G7 (3.1 kHz).
- **The top octave rounded off** (`rsea_cap`, G7): a QUARTZ ring's overtones and AMETHYST's upper partials sound an
  octave down when over G7. QUARTZ's FM glass is a little less bright when met hard (TONE 20 + vel/2, was 24 + 2vel/3),
  AMETHYST's bell too (32 + vel/2, was 40 + 3vel/4). SALT's tick is darker (band 98, was 108) and a little quieter.
- **The singing crystal** (`SK_SEA_SING`, before a break) climbs less far in brightness (TONE 30 to 150, was 40 to 230).
- **Breaks in a pile**: a crystal breaking within about 100 ms of others has its breath softer (half with one, a third
  with two). In FIRST this fires rarely (1 to 9 breaths a minute), because most piles there are QUARTZ, whose breath sits
  inside its chime.

Unchanged: what the seam does. Every break, shard, tap, kin and song happens at the same moment with the same note, size
and quality; only the velocity of a breath in a pile is lower (the event lists beside this file: identical but for 9, 1
and 1 breath velocities at STRESS 1, 4, 8). Sound numbers keep their meaning (7 is still the sound under a break, now
the breath; `docs/PROFILE.md`), so old saves and loops play, gentler. SHARD, STONE, OPAL and KIN are unchanged.

## The numbers (the same scripted minute, 6-66 s, before -> after)

| STRESS | noise against tone | at a break (200 ms after each) | energy above 4 kHz | loudest sample | noise's peak |
|---|---|---|---|---|---|
| 1 | -8.6 -> -18.9 dB | -8.3 -> -18.6 dB | -4.9 -> -9.5 dB | -12.1 -> -16.6 dBFS | -14.0 -> -31.3 dBFS |
| 4 (default) | -8.0 -> -18.5 dB | -7.7 -> -18.2 dB | -4.9 -> -10.1 dB | -12.1 -> -16.5 dBFS | -13.5 -> -30.7 dBFS |
| 8 | -8.2 -> -18.6 dB | -7.9 -> -18.3 dB | -4.8 -> -10.2 dB | -11.1 -> -16.8 dBFS | -13.6 -> -30.8 dBFS |

The tone's own peak (about -17 dBFS) and the loudest 10 ms (about -27 dBFS) stay where they were: the seam is not
quieter, its noise is. Full tables: `before-numbers.txt`, `after-numbers.txt`.

FM-1 image 564,524 -> 565,228 B (+704; RAM 93,508 -> 93,524). The measuring hook is host only (the image was
unchanged by it). Test suite 298/298 in the worktree (`song_share_test` needs `build/emu`, made by `web/emu/build.sh`
first in a fresh worktree).

## Listen

`before-stress4.m4a` / `after-stress4.m4a` and `before-stress8.m4a` / `after-stress8.m4a`: the same minute (4-64 s of the
run) of the seam alone, FIRST at its default knobs, a shake of the rock every 10 s, at STRESS 4 (the default) and 8.

## Make it again

```
PYTHON=<a Python with numpy> docs/seam-softer/make.sh after
```

`make.sh` plays `tests/scripts/seamrun.txt` with `SEAMRUN=<stress>` (host only, `ac_hall.h`) at STRESS 1, 4 and 8, three
times each: as heard, the noise waves alone (`SEAMMUTE=tone`) and the tonal ones alone (`SEAMMUTE=noise`; a silenced
note still sounds at no level, so voices are stolen as before and nothing else changes). `analyze.py` measures and
writes the event lists.

## Choices that are mine, for Ben to overrule

- The breath's level (about 19 dB under the break) and colour (smooth, not clicks; 1 kHz low-pass, 120 ms). The brief
  allowed "at most" a breath; it could go quieter still, or away.
- G7 as the ceiling for a crystal's ring, and the chime moving down together rather than each partial folding.
- How much less bright QUARTZ, AMETHYST and the singing crystal are when met hard.
- The pile-up fall (half, a third) and its 100 ms window.
- The rock's shake (a low rumble, `sea_top`) is left as it was: it measured dark and quiet.
- `tests/rvoice_level.py`: the breath must now sit 14 to 24 dB under the break (it was 4 to 14 for the crackle).
  `tests/rvoice_ref.txt` needed no change: the voices changed are all measured against 0.29's, and stay within 2 dB of
  them (QUARTZ +1.6/+0.8, AMETHYST +1.4, SALT -1.0, BREAK -0.1 dB); the unchanged ones ask the synth what they asked.

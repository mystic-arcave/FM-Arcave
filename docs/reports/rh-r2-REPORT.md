# R2: a quieter room and the status strip (Ben's points 11 and 12)

Branch `rh/r2`, from `main` at 51ff34a (gate `rh-gate-a`). Nothing has run on a real FM-1.

## Done

**A quieter room** (`ac_hall.h`: `RSEEN_GOING`, `rm_going`, `rm_set_going`, `rm_quiet_in`)
- A room the player has not yet set going comes in with only **ROOTS**, the instrument by the door, playing. The other three stand stopped (no PLAY sound for them). This covers a new save, a 0.30 save with a room in it, and a save with no room.
- The room counts as "set going" the first time the player starts or stops an instrument: a STOP key at the pool or in the quick mix, the pool's PLAY (everything), or PLAY inside an instrument (also while open in EDIT). It is never set in a friend's room.
- From then on each instrument comes back as it was left. Its `run` byte was always in the save but was ignored on loading (every instrument was forced on). Mute, solo and levels were already kept.
- Where it is kept: bit 5 of the room's `seen` byte (`RSEEN_GOING`), next to R1's Hat bit 4. Every save from before has it 0, so it needs no new save part and no version change.
- An instrument open in EDIT holds still, but it is saved as playing.
- The pool's "everything stopped" flag now matches what is loaded, so with nothing playing, PLAY at the pool starts all four.
- COMING IN: STOPPED in the room settings still stops everything, as before.

**The status strip** (`ac_room.h`: `rm_status`, `rm_room_bar`)
- Four small discs in the top bar, one per place, in its instrument's colour, in room order (ROOTS, GEODE, RACK, SEAM, or what is loaded there):
  - **filled** = playing, with a tick above it on each beat
  - **outline** = stopped
  - **dim with a bar through** = muted
  - **white ring** = solo
  - **dim, no bar** = not heard because another is solo
- Inside an instrument, that instrument's cell is lit behind its disc.
- Shown in the room view (a small bar top right, hidden while zooming into a station), inside every instrument, and at the pool (its head is the same one). The four-way view keeps its own look: no strip there.
- A header tag (STOPPED, EDIT) that would run into the strip is left out; none of the four built-in names does.

## Choices the plan did not make
- I counted the pool's STOP key, the pool's PLAY (everything) and PLAY in an instrument as "set going". Mute and solo do not count.
- The "silent because another is solo" state: dimmed, with no bar.
- The strip is also shown at the pool.
- In the host tests the room still comes in with all four playing unless `ROOMQUIET=1` is given, the same way R1 used `ROOMHAT`. Without this, every older room test would change. The FM-1 and the browser build always use the new rule.

## Tests
- `tests/roomquiet_test.sh` (area room; scripts `roomquiet*.txt`): pixel-free, reading the game's own "room comes in" and "strip" lines. It checks:
  - a new save comes in with ROOTS alone
  - the strip in the room, in ROOTS, at the pool and in GEODE
  - GEODE started, RACK muted, SEAM solo, and that room coming back as left
  - a room saved but never set going comes back quiet
  - 0.30 saves: `save-0.30-room-lessons-off.bin` and Ben's kind `save-0.30-bloom.bin`
  - the Hat over the quiet room: he goes in on ROOTS and leaves only ROOTS playing
  - without `ROOMQUIET`, the room as before
- Whole suite (perl alarm 2700): 376 passed, 3 failed. All three failures were browser tests that expected every instrument live in a new room: `room_test` (both delays) and `machines_test` (THE SPRING made no sound). The fix is in the tests, not the rule. `room_test`: A starts the other three with their STOP keys in the quick mix. `machines_test`: PLAY on THE SPRING once it is open. After the fix: those 3 pass, as do `roomquiet_test`, `machines_page_test` and `lang_check`.
- `mm_build.py` builds every machine and instrument (catalog: 3 machines, 4 instruments). I did not touch them.
- `merge main`: already up to date (main 51ff34a). M4 had not landed when I finished.

## Also done (asked by the lead)
- `docs/manual/room.md`, *Getting in*: ROOTS alone until the room is set going, then the room as left. A new paragraph on the strip, and the COMING IN row. `web/site/machines/index.html` regenerated with `tools/manual_html.py`; `--check` passes.

## Sizes
FM-1 image **537,164 B** of 581,564 (main 51ff34a: 536,476 B, so +688 B). RAM 94,628 B, pool 342,200 B, both unchanged. Browser build 1,591,114 B wasm.

## Pictures
`docs/reports/rh-r2/`, from the browser build (a new save):
1. coming in
2. the room after the Hat's REC (ROOTS alone)
3. in ROOTS
4. the pool after GEODE is started and RACK muted
5. SEAM solo
6. in GEODE

## Untested
- Nothing has run on an FM-1.
- I have not checked how the strip reads at arm's length on the real screen; the discs are 7 px across.
- Friends in the room: the guest rule is in the code (`rn_guest`), but no test covers it beyond `room_test.mjs` still passing.

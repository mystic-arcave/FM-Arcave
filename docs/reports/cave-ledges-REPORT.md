# The cave's three machine ledges, spread (stage cave/ledges, 2026-12-03)

Ben, 2026-12-03: "the 3 mystic machine ledges need to be spread a bit further apart. Currently when all the lights are
restored and everything is moving there is visual tearing around that dense area of the screen and going a little bit
higher and out won't hurt" (an Arcave Attic above the Arcave, reached by the double jump, will come later).

Branch `cave/ledges` from 0579871. Commits: c7b090b (host-only counting and log lines), 3a04431 (the layout and its
tests), then the pictures and this report.

## Done

- **The layout** (`firmware/src/arcave/ac_cave.h`, every place by a `CV_` name):

  | | before | after |
  |---|---|---|
  | step between ledges (`CV_STEP`) | 56 | **72** |
  | ledge 1 (`CV_L1_*`), its machine | 640-830 at y 344, machine x 740 | 640-830 at **328**, machine x **750** |
  | ledge 2 (`CV_L2_*`), its machine | 372-560 at 288, machine 466 | **340-540** at **256**, machine **440** |
  | the cap for ledge 3 (`CV_CAPB_*`) | 586-612 at 312 | **566-592** at **280** (still 24 under ledge 2, at its end) |
  | ledge 3 (`CV_L3_*`), its machine | 612-800 at 232, machine 706 | **592-780** at **184**, machine **656** (its left end, over ledge 1's right end) |
  | the high right ledge, tunnel mouth, scores board (`CV_HR_*`) | 788-866 at 176 | 788-866 at **112**; tunnel 112 down to 172 (`CV_TUN_Y1`) |
  | the ring (`CV_RING_Y`) | (670, 60) | (670, **-4**): 116 over the high right ledge, as before |
  | the roof (`CV_ROOF_Y`), camera top (`CV_CAM_Y0`) | 8, 28 | **-56, -36** |
  | the right booster's throw (`CV_BOOST_R`) | 492 px/s | **556** (lands on the high right ledge, as it did) |
  | the cap by ledge 1, the high left ledge, gift shop, door, chimes, its cap, left booster, ground, well, Hat, jukebox | | unchanged |

  **The cave is 64 px taller**: everything from the high right ledge up (and the roof right across) went up by 64. The
  chimes keep their place, so their strings from the roof are 64 px longer. Nothing new is in the top middle of the
  roof. The ledge mushrooms, the light strings between the ledges, the second cap's stalk, the walls (from
  `CV_ROOF_Y + 32`), the tunnel's door and its name, the camera's limits (also in `arcave.c` coming out of the music
  room) all follow from the names. The default test place (`AC_TEST_X/Y` in `arcave.c`) is now ledge 2's machine by name.
- **Every route, walked by the game's own physics** (`tests/ledges_test.sh`, area `cave`; the host log now says where
  each time in the air ends: `cave: Rock lands on ledge 2 at x 512`, `cave: Rock bounces on ...`, `cave: Rock hops big
  at ...`, `cave: chime N rung`, `cave: through the door into the music room`):
  - the whole climb in one run from the ground: a white key's hop onto the cap by ledge 1, thrown onto ledge 1; rolled
    left, a big hop off its end onto ledge 2; rolled right off ledge 2's end onto the cap for ledge 3, thrown onto
    ledge 3; a big hop onto the high right ledge; down the tunnel, PLAY, the music room. Checked in that order and
    never down to the ground.
  - the right booster onto the high right ledge; the left booster onto the high left ledge (the `boost` test now checks
    the landing too); the ring from the high right ledge (`ringjump`, AT moved); the tunnel (`tunnel`, `tunnelslow`);
    the gift shop (`giftshop`, unchanged).
  - no shortcut: the biggest single hop from the ground under ledge 2, or from ledge 1 under ledge 3, comes back down.
  - the chimes: four passes from the high left ledge by its cap ring all five (that corner is unchanged; the same
    passes ring the same chimes in the old layout). The third secret, the hollow, is on the course (`hollow`, untouched).
  - mutation checks: ledge 2's end pulled in to 480 fails the climb; `CV_STEP` 90 fails the booster and the no-shortcut
    check.
- Tests that put Rock on a ledge moved with it: `AT=466,274` -> `440,242` (ledge 2), `740,330` -> `750,314` (ledge 1),
  `706,218` -> `656,170` (ledge 3, `ms_m2_test.sh`), `850,167` -> `850,103` and `840,160` -> `840,96` (the high right
  ledge); also in `ms_m3_test.sh`, `ms_m4_test.sh`, `mm3_test.sh` and `docs/wide/places.txt`.

## Measured (host, `PXCOUNT=1 PXSWEEP=1`, the jukebox mended, all lights, the three machines built in and animating)

`cave_pxsweep` (host only) draws the lit cave at every camera place (8 x 4 px grid) and logs what each view writes:
pixels solid and blended (`galpha` under 256), see-through discs of radius 8+, the most blended layers on one pixel,
pixels under 3+ layers, and (camera still, 8 frames of 20 ms) what `ac_present` would send. `gclear`'s 57,600 a frame
are not counted. The densest view Rock gets standing anywhere on a ledge:

| standing on | before: filled (blended), discs, px under 3+ | after |
|---|---|---|
| ledge 1 (the densest, before and after) | **39,785** (34,044), 20, 961 | **31,242** (26,673), 16, 445 |
| ledge 2 | 15,347 (12,829), 8, 196 | 15,550 (12,154), 7, 169 |
| ledge 3 | 17,268 (14,043), 8, 377 | 15,435 (12,909), 6, 323 |
| high right ledge | 16,901 (13,504), 7, 290 | 14,615 (11,290), 6, 285 |

So the densest ledge view writes 21 % fewer pixels and 22 % fewer blended ones, with 4 fewer see-through discs and half
the pixels under three or more layers. The deepest pile is 4 layers before and after. Before, that view (camera 592,156)
held the whole of ledge 3's NIGHT BLOOM over ledge 1's CRYSTAL ROAD; after (576,140) only the foot of ledge 3's
pot shows at its top. Pictures: `docs/reports/cave-ledges/densest-before.png`, `densest-after.png` (2x, no Rock).

**What dominates**: the mushrooms' glow discs, big and faint (alpha 2-4 of 32, radius 18 + size/4, up to 55 px). In
the densest ledge view they are about 26,100 of 34,000 blended pixels before and 21,100 of 26,700 after (77-79 %); the
machines' own glows, the caps' and the light strings are the rest. There is no cheap invisible fix: every glow pixel
does change the picture a little, so skipping or shrinking them would show. If Ben wants more, the visible choices are
smaller glows on the ledge mushrooms or one mushroom fewer per ledge.

**Honest limits**:
- The costliest view in the whole cave is not at the ledges: it is the ground by the Hat and the jukebox (camera
  368,184: 46,101 filled before, 45,310 after; the jukebox's r40 glow, the Hat's r30 and the big ground mushrooms).
  The ledges' views were cheaper than that already. So if the tearing is about the time to draw, the ground by the Hat
  should tear as much; if it is about the screen being written while the LCD shows it (a full redraw every frame while
  the camera moves, `ac_present` sends whatever changed with no sync to the panel), it shows most where bright detail
  moves, which the spread does reduce at the ledges.
- The host cannot show tearing. **What Ben should look at on his FM-1**: with the jukebox mended and every light on,
  climb from the ground to the tunnel and stand on ledge 1 under ledge 3, then roll along the ground past the Hat and
  the jukebox. If the ledges no longer tear but the ground by the Hat does, the cause is the redraw, not the density,
  and the fix is in the present path; if neither does, the spread did it.

## Pictures

- `docs/reports/cave-ledges/before.png`, `after.png`: the whole cave, x -240 to 1112, y -120 to 480, 1:1, everything lit
  (stitched from host views; Rock stands on the ground at x 160).
- `docs/reports/cave-ledges/densest-before.png`, `densest-after.png`: the densest ledge view, 240 x 240 at 2x.
- `docs/wide/`: cave-lit, cave-ledges, cave-stall, cave-dark and tunnel at 16:9 and 21:9 made again (as `make.sh` makes
  them). Not the sheets (`sheet-places-*`, `sheet-all-16x9`) and not shop: made again here, the music room's pictures
  differ too (other stages' work since they were last made), so I left those for one full `docs/wide/make.sh` run.

## Choices that were mine

- 72 px steps (the lead's 68-76), the same for all four steps, so the cave grows 64 px. The big hop rises about 100 px,
  so 72 leaves room; 1 -> 2 is a big hop at a good roll (it lands from x 699 down to 624 at the edge, a wide window).
- Ledge 2 out to the left (340-540), ledge 3 starting where its cap ends, machines placed apart: ledge 1's at 750 (not
  further right: at 770 the right ramp's pull starts, which also acts on ledge 1, as it always has), ledge 3's at 656.
- The right booster throws harder (556) so it still lands on the high right ledge. The quirk that it also fires on
  ledge 1's right end (it always did) is kept.
- The roof goes up right across, not only on the right. The camera may now go 64 px higher everywhere, so the room up
  on the left is framed with Rock lower on the screen and the roof showing above it.
- Old shortcuts kept as they were (checked against the old layout with the same inputs): the cap by ledge 1 can still
  bounce Rock onto the cap for ledge 3, or (steered left) onto ledge 2's right end; the cap toward the chimes can still
  throw Rock onto ledge 2. The cap-by-ledge-1-to-ledge-2 one is now only just possible (the cap's throw tops out about
  2 px over ledge 2; it had 34 px). Say if it should go (ledge 2 a few px higher, or that cap a few lower).

## Not done / untested

- Nothing ran on an FM-1. Tearing is unproven either way (above).
- `ac_dj.h` untouched; the double jump has more height to cover now (its own tests are in the `cave` area).
- The browser build was built and its tests in these areas pass (touch_test too); not played by hand. Touch places
  follow the drawing and were not changed.

## Sizes

- FM-1 image: 528,028 B of 581,564 at 0579871; after: **528,060 B** (+32; RAM 93,764 and pool 342,200 unchanged).
- Browser build `web/emu/build.sh 0.31`: builds (1,575,132 B wasm).

## Tests

`JOBS=2 sh tests/run_arcave_tests.sh cave machines`: 89 passed, 1 failed (song_share_test: no browser build yet in
the worktree); after `web/emu/build.sh 0.31`, song_share_test, machines_test, install_flow_test, modes_test and
touch_test pass. The whole suite is the lead's.
- Host-only code (counting, log lines) is under `AC_PXCOUNT` / `DINGHY_HOST` and does not reach the FM-1.

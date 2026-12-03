# Machine slots, stage M5: installer and MACHINES page

Branch `ms/m5` (worktree `FM-ARCAVE-m5`), from `main` at 52dee33 (ms-gate-a). Only web files, tests and docs changed.
Nothing pushed or tagged.

## Done

- **`web/lib/install_flow.js`** (new, in `web/lib` because `make_site.py` copies that folder whole). It holds:
  - the one bar (`Bar`, `shares`): it never goes back, and it reaches 100 only through `done()`.
  - `plan`: the rule for KEEP and for a fresh FM-1. A ledge without a working machine gets the machine its save puts
    there; CHOOSE picks override it.
  - `machinesIn`: sends and checks each machine. A failure is sent again once by itself, then the player gets
    TRY AGAIN or LEAVE IT OUT.
  - `install`: firmware, restart, language, machines, then DONE.
- **`web/install/index.html`**:
  - The bar covers everything, with `DO NOT UNPLUG UNTIL THIS PAGE SAYS DONE` on every line before DONE.
  - FIND reads an FM-ARCAVE FM-1's ledges, then asks `YOUR FM-1 HAS FM-ARCAVE[ v]. CHANGE ITS MYSTIC MACHINES OR
    INSTRUMENTS?` with KEEP THEM / CHOOSE. CHOOSE opens an inline picker (selects) for the 3 ledges and 4 places.
  - **THE MACHINES ALONE** sends the machines without the firmware, by USB or Bluetooth.
- **`web/site/machines/index.html` and `web/emu/machines.js`**:
  - The three are offered from the catalogue when the firmware does not carry them (`info.builtin`); 4 machines for
    3 ledges.
  - An empty ledge is drawn as `AN EMPTY CABINET` (`s.empty`), and the page has words for a locked FM-1.
  - **Lead's addition:** the pressed load button fills with the transfer, shows SENDING n% then LOADED or DID NOT GO IN,
    and the other buttons are disabled meanwhile. The top bar stays.
  - Load buttons are found by `data-key` (`keyOf`, `showFill`, `filling`, `sendFilling`), so W1's layout can reuse them.
- `docs/MACHINES.md`: the installer described.

## Tests

- `tests/install_flow_test.mjs` (Node):
  - a fresh FM-1;
  - a 0.30 FM-1 with KEEP;
  - CHOOSE;
  - a damaged machine retried, and one skipped;
  - a machine with no file;
  - the machines alone by Bluetooth.
- `tests/install_page_test.mjs` (headless Chrome, FM-1 in the page):
  - FIND and the question;
  - CHOOSE, then INSTALL to DONE;
  - THE MACHINES ALONE with TRY AGAIN and LEAVE IT OUT;
  - the MACHINES page, including the filling buttons.
- Whole suite: **386 passed, 0 failed**. I reran the three machine and install tests on the final files: 3 passed.

## Sizes

- FM-1 image 580,228 of 581,564 B, unchanged from M1. RAM 96,356 B. Machine files unchanged.

## Choices the plan did not make (mine)

- **Bluetooth.** The firmware write stays USB-only, as `fm1ota.js` is. Bluetooth is offered for the machines alone,
  and only works if Bluetooth was on in the FM-1's settings before the update.
- **Version in the question.** The identity does not carry FM-ARCAVE's version. The question names a version only when
  the identity equals this page's product.
- **KEEP overwrites a waiting machine.** KEEP loads a built-in machine over a loaded machine that was only waiting
  in that ledge's slot.
- **DONE with LEAVE IT OUT.** DONE still comes after LEAVE IT OUT, with the machine left out named.
- **Bar weights** are rough seconds.
- **Test stand-ins.** Tests use GLOW CAPS' file under numbers 0-2, and tell the browser build it carries none of the
  three (`builtin` 0).

## Untested

- Nothing has run on a real FM-1: no OTA, no lock, no Bluetooth.
- Bluetooth is tested in Node only, not in the page.
- DID NOT GO IN on a button is not tested.

## For other stages

- M2-M4: catalogue numbers 0-2 with `fm1: true` are what the installer looks for.

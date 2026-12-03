# The manual's sources

The manual at the bottom of the MACHINES page (`web/site/machines/index.html`, `#manual`; the Hat's QR code in the
music room points there) is written from the three files here, in this order: `machines.md`, `room.md`,
`instruments.md`. Change the Markdown, then run

    python3 tools/manual_html.py

which writes it into the page between its two manual markers. `tests/machines_page_test.mjs` fails while the page
and the Markdown differ (`tools/manual_html.py --check`), and while any card of the catalogue, or any machine or
instrument in `build/machines/catalog.json`, has no entry `#manual-<name>` (the name in small letters, spaces as `-`).
A new loadable machine or instrument therefore needs its entry here: a `##` heading with that anchor, in
`machines.md` or `instruments.md` (`(loadable)` after the name marks it so).

The Markdown is a small part of Markdown (the tool's header says which). Write for players: short sentences, the
game's own words in CAPITALS, words on the screen in backticks, checked against the code.

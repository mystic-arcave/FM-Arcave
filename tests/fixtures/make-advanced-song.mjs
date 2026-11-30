// SPDX-License-Identifier: GPL-3.0-only
// An ADVANCED song as the jukebox's ADVANCED recording will keep it (docs/ADVANCED.md, "The format"; F8 stage 0): the
// song head of 40 bytes, made in 3, and three tracks in event layout 1 (bars and patterns). No firmware plays it yet; it
// is here so the tests can show that every route keeps it byte for byte (tests/advsong_test.mjs, tests/advsong_keep.sh).
//   node tests/fixtures/make-advanced-song.mjs [out]     (default: tests/fixtures/advanced-song.bin)
// The same bytes every time: the tests also check the file is what this script writes. Layout 1 is a draft, not frozen:
// if ADVANCED.md's tables change before the first advanced song leaves Ben's FM-1, change this script with them (written
// to the page as it stood on 2026-11-30 00:38: four tracks and the KIT, the head's bar in bytes 37-38).
import { writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";

const w16 = (u, i, v) => { u[i] = v & 255; u[i + 1] = v >> 8 & 255; };
const BAR = 384, REST = 255;

// a track: role (0 melody, 1 bass, 2 hits), its SOUND (0-11, 12 the KIT), bytes an event (4, 5 or 6), the settings that
// differ from 0, the 16 bars (the pattern each names, 255 a rest), and its events [pattern, tick, velocity, note or hit,
// length in 6 ticks, TONE (15: the track's), repeats (0 once .. 3: 4 times), chance (0 always .. 3: 25 %)]. The KIT
// (track 0, SOUND 12) has 96 bytes of settings: the 32, then eight for each of its eight hits [MADE OF, TUNE's note,
// TUNE's cents (signed), FALL (how far | how fast << 4), LENGTH, TONE | BREATH << 4, LEVEL | PAN << 4, STOPS | STAYS DRY << 4]
const KIT = [
  [0, 36, 0, 6 | 3 << 4, 60, 4 | 0 << 4, 8 | 8 << 4, 0],          // a kick: skin, falling
  [0, 50, -12, 1 | 5 << 4, 40, 9 | 4 << 4, 7 | 8 << 4, 0],        // a snare: skin and breath
  [5, 90, 0, 0, 12, 12 | 6 << 4, 5 | 10 << 4, 4],                 // a closed hat (hiss), stops the open one
  [5, 90, 0, 0, 60, 12 | 6 << 4, 5 | 10 << 4, 0],                 // the open hat
  [1, 64, 25, 2 | 2 << 4, 20, 6, 6 | 5 << 4, 0],                  // a wood block
  [2, 77, -30, 0, 90, 10, 4 | 11 << 4, 1 << 4],                   // a bell of metal, staying dry
  [4, 60, 0, 0, 8, 8, 6 | 8 << 4, 0],                             // a snap
  [7, 40, 0, 4 | 1 << 4, 30, 3 | 2 << 4, 3 | 8 << 4, 0],          // crackle
];
const TRACKS = [
  { role: 2, sound: 12, eb: 4, track: 0, level: 13, pan: 8, set: { 0: 1, 1: 2, 15: 2 }, kit: KIT,
    bars: [0, 0, 0, 1],
    ev: [
      ...[0, 192].map((t) => [0, t, 110, 0]), ...[96, 288].map((t) => [0, t, 100, 1]),
      ...[0, 48, 96, 144, 192, 240, 288, 336].map((t) => [0, t, 70, 2]),
      ...[0, 192].map((t) => [1, t, 110, 0]), [1, 96, 100, 1], [1, 288, 100, 1], [1, 336, 90, 1, 0, 0, 0, 2], [1, 360, 90, 1, 0, 0, 0, 1],
    ] },
  { role: 1, sound: 7, eb: 5, track: 1, level: 12, pan: 7, set: { 0: 0, 1: 1, 2: 3, 7: 6, 8: 1, 11: 2, 12: 3 },
    bars: [0, 1, 0, 1],
    ev: [[0, 0, 100, 36, 16], [0, 192, 96, 43, 16], [1, 0, 100, 41, 16], [1, 192, 96, 36, 24]] },
  { role: 0, sound: 1, eb: 6, track: 2, level: 11, pan: 9, set: { 0: 4, 1: 5, 6: 6, 7: 9, 8: 2, 9: 1, 10: 3, 11: 1, 12: 4 },
    bars: [0, 0, 1, REST],
    ev: [[0, 0, 90, 72, 8, 15, 0], [0, 96, 80, 74, 4, 15, 1], [0, 192, 90, 76, 8, 6, 0], [0, 288, 85, 79, 0, 15, 0],
         [1, 0, 100, 79, 16, 8, 0], [1, 192, 90, 76, 32, 15, 2]] },
];

export function advancedSong() {
  const head = new Uint8Array(40);
  head[0] = 40; head[1] = TRACKS.length;          // (the name, 2-13, stays empty: it is YOUR SONG)
  w16(head, 14, 1200);                            // 120 BPM
  w16(head, 16, 4 * BAR);                         // four bars
  head[18] = 4; head[19] = 255; head[20] = 255;   // ALL KEYS
  head[21] = 3;                                   // made in 3: the jukebox's ADVANCED recording
  head[22] = 1;                                   // it loops
  head[24] = 1; head[25] = 4; head[26] = 5;       // the layout's revision 1, 4 bars, swing 55 %
  head[27] = 1;                                   // the sound engine's revision it was made with
  head[28] = 3; head[29] = 6;                     // chamber 1: PHASER at 6
  head[30] = 0; head[31] = 0;                     // chamber 2: empty
  head[32] = 3; head[33] = 4;                     // the echo: three sixteenths, 4 back
  head[34] = 1; head[35] = 2; head[36] = 0;       // the reverb's size, the whole song's drive, snap to sixteenths
  head[37] = 16; head[38] = 0;                    // the bar: 16 steps of a sixteenth (24 ticks: 384)
  const parts = TRACKS.map((t) => {
    const ev = t.ev.slice().sort((a, b) => a[0] - b[0] || a[1] - b[1]);
    const nset = t.kit ? 96 : 32, hl = 12 + nset, p = new Uint8Array(hl + t.eb * ev.length);
    p[0] = hl; p[1] = t.role; w16(p, 2, 1);       // the jukebox's voice
    w16(p, 4, ev.length); p[6] = t.eb; p[7] = 0; p[8] = t.level; p[9] = t.pan; p[10] = nset; p[11] = 1;   // layout 1
    for (const [k, v] of Object.entries(t.set)) p[12 + Number(k)] = v;
    p[12 + 3] = 0;                                // (the chorus that was)
    p[12 + 4] = t.sound;
    p[12 + 5] = 3;                                // chamber 1's EFFECT, the same in every part
    p[12 + 13] = 0; p[12 + 14] = t.track;
    for (let b = 0; b < 16; b++) p[12 + 16 + b] = b < t.bars.length ? t.bars[b] : REST;
    if (t.kit) t.kit.forEach((h, k) => h.forEach((v, j) => { p[12 + 32 + 8 * k + j] = v & 255; }));
    ev.forEach(([pat, tick, vel, note, len = 0, tone = 15, rep = 0, chance = 0], i) => {
      const at = hl + t.eb * i;
      w16(p, at, tick | pat << 9 | chance << 13);
      p[at + 2] = vel; p[at + 3] = note;
      if (t.eb >= 5) p[at + 4] = len;
      if (t.eb >= 6) p[at + 5] = tone | rep << 4;
    });
    return p;
  });
  const g = new Uint8Array(40 + parts.reduce((a, p) => a + p.length, 0));
  g.set(head, 0);
  let at = 40;
  for (const p of parts) { g.set(p, at); at += p.length; }
  if (g.length > 1904) throw new Error("the advanced song is over 1,904 bytes");
  return g;
}

if (process.argv[1] === fileURLToPath(import.meta.url)) {
  const out = process.argv[2] || new URL("./advanced-song.bin", import.meta.url);
  const g = advancedSong();
  writeFileSync(out, g);
  console.log(`advanced song: ${g.length} bytes, ${g[1]} tracks in layout 1, made in ${g[21]}`);
}

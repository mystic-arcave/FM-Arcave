#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The mystic machines and the music room's instruments that are loaded, not built in: each firmware/machines/NAME.c
and firmware/instruments/NAME.c as a file the MACHINES page sends to an FM-1, and the catalogue the page shows.

    tools/mm_build.py [--browser-only]   -> build/machines/NAME.mmach, NAME.minst, build/machines/catalog.json

(An instrument is built exactly as a machine is, and what follows holds for both; its header is mi.h's.)

A machine is compiled alone (it reaches the firmware only through mm_api_t: firmware/src/arcave/mm.h) and linked for
slot 0 of the machine bank (firmware/machine.ld), its header first. It is linked a second time two slots on: every
32-bit value that moved by exactly that much and points into the machine is an address in it, at whatever halfword it
sits (pi32v2 loads a 32-bit constant with a 48-bit instruction, the value at its second halfword). The file lists
those places, and the page adds the slot's distance to each before sending, so one file goes into any slot. Anything
else that moved (an address split across instructions) fails the build: such a machine could only run in slot 0.

    NAME.mmach   the image as slot 0 holds it (its size and CRC-32 written into its header), then the places (u32
                 each), their count, "MMRL", the image's length (u32 each, little-endian)

--browser-only (or no JieLi toolchain): the files hold a header and no code. The browser game takes them (it has every
machine built in and only asks which one a slot holds); an FM-1 refuses them, and the catalogue says so ("fm1": false).

MACHINES and INSTRUMENTS below are the catalogue: add yours there (docs/MACHINES.md)."""
import json
import os
import re
import struct
import sys
import zlib
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SRC / "tools"))
FW, OUT = SRC / "firmware", SRC / "build"
MM_H = (FW / "src" / "arcave" / "mm.h").read_text() + (FW / "src" / "arcave" / "mi.h").read_text()


def mm(name):
    m = re.search(rf"#define {name} (0x[0-9A-Fa-f]+|\d+)u\b", MM_H)
    if not m:
        raise SystemExit(f"mm.h, mi.h: no {name}")
    return int(m[1], 0)


API, MAGIC, NSLOT, SLOT, BASE, STATE_MAX, HEAD = (mm(n) for n in
                                                  ("MM_API", "MM_MAGIC", "MM_NSLOT", "MM_SLOT", "MM_BASE", "MM_STATE_MAX", "MM_HEAD"))
MOVE = (NSLOT - 1) * SLOT                      # the second link: two slots on
I_API, I_MAGIC, I_NSLOT, I_STATE_MAX = (mm(n) for n in ("MI_API", "MI_MAGIC", "MI_NSLOT", "MI_STATE_MAX"))
# what differs between the two kinds: the folder, the file's ending, the object's name, the first word, the API, the
# most RAM, and the places in the header (after its first twenty bytes) that must hold addresses inside the file
KINDS = {
    "machine": ("machines", "mmach", "mm_machine_", MAGIC, API, STATE_MAX, {HEAD + 4 + 4 * k for k in range(6)}),
    "instrument": ("instruments", "minst", "mi_instrument_", I_MAGIC, I_API, I_STATE_MAX, {HEAD + 4 * k for k in range(7)}),
}
RELOC = 0x4C524D4D                             # "MMRL"

# the catalogue: (file name, its number, its name, its version, a line about it[, the API it is built for])
# The API: the MM_API (MI_API) the file says it needs. Left out: whatever its source says, which for a source that
# writes MM_API is the newest. Given: the source is compiled with -DMM_API=<n>u (or -DMI_API), so a machine that uses
# nothing newer goes on running on every FM-ARCAVE from that API up, and its file stays the same bytes when the API
# grows (GLOW CAPS version 2 was built for MM_API 1 so; version 3 uses held notes and says 2).
MACHINES = [
    ("glowcaps", 16, "GLOW CAPS", 4,             # 4 (F1, 2026-12-03): EDIT its own (MMF_EDIT, the bass nudge); 3 (2026-12-01):
                                                 # the holding game, for MM_API 2 (2: its sides, MMF_SIDES)
     "Sixteen caps, one for each key of the bottom row. Light gathers on the roof and pours down on a cap: hold its key "
     "while it pours and the cap opens, sings and drinks. Three difficulties. Needs FM-ARCAVE with held notes (MM_API 2).", 2),
    ("road", 0, "CRYSTAL ROAD", 1,               # 1 (M4, 2026-12-03): the built-in machine moved out, its cards and lesson too
     "A song of the jukebox, or your own, comes down the road as crystals; play each on its key as it reaches the line. "
     "Three difficulties, a best and three crystals for every song, and a lesson that shows how. Was built into "
     "FM-ARCAVE up to 0.30; needs MM_API 3.", 3),
    ("bloom", 2, "NIGHT BLOOM", 1,               # 1 (M2, 2026-12-03): the built-in machine moved out, its lesson too
     "Spores drift down the night; turn the ring and catch them in the bloom's cup. Five lives, three difficulties, "
     "and a lesson that shows how. Was built into FM-ARCAVE up to 0.30; needs MM_API 3.", 3),
    ("juice", 1, "JUICE WORKS", 1,               # 1 (M3, 2026-12-03): the built-in machine moved out, its lesson and opening too
     "Four taps of mushroom juice and the tickets to fill: open the taps with the knobs, set glasses under them with the "
     "keys, serve what each ticket shows. Five drops, three difficulties, and a lesson that shows how. Was built into "
     "FM-ARCAVE up to 0.30; needs MM_API 3.", 3),
    ("serpentine", 17, "SERPENTINE", 1,          # 1 (2026-12-04): the first
     "Rock rolls over a song's bar and gathers its melody note by note; each note joins the line behind him and plays "
     "in the song from then on. Never roll into your own line. Choose the song as on CRYSTAL ROAD: its tempo is the "
     "speed, and the song speeds up as it is gathered. Power-ups pulse in the buttons FX to LFO. Three difficulties, "
     "three verses a song. Needs MM_API 3.", 3),
    ("slingbells", 18, "SLING BELLS", 1,         # 1 (2026-12-05): the first
     "A big jellyfish holds Rock in its tentacles: pull him back with the knobs, let go with a key, and he flies. Wake "
     "the little jellyfish asleep in the reef by touching them or knocking the stones from under them, bounce off the "
     "big bells, which ring in the song's scale, hop and roll on while under way. Let go on the beat for double. "
     "Three difficulties, up to eight reefs. Needs MM_API 3.", 3),
]
# built like the catalogue's machines, for the tests, and in no catalogue (the MACHINES page never offers them)
TEST_MACHINES = [
    ("test_api3", 32766, "LESSON TEST", 1, "MM_API 3's lesson and helpers, for tests/mm3_test.sh", 3),
]
INSTRUMENTS = [
    ("spring", 16, "THE SPRING", 2,              # for MI_API 1, as its source says (so its header is as short as before 4; 2: a softer pebble, 2026-12-14)
     "Warm water over sixteen vents. A vent lets a bubble go when its pressure is up; the bubble is silent until it "
     "meets the surface and pops. A current carries bubbles into each other, lily pads hold them for the beat, and a "
     "frog jumps in on time.", 1),
    ("mill", 23, "THE DRUM MILL", 1,             # for MI_API 4: EDIT says SOUND, RHYTHM, TUNE, PLAYS
     "A drum machine. Each key is a drum track: a drum, and over it a cog whose teeth are its rhythm, turning once a "
     "bar. A great wheel in the middle lets each track play only in its part of the turn, the cogs ride a belt from "
     "drum to drum, and the miller walks round giving each drum a push. Needs FM-ARCAVE with MI_API 4.", 4),
    ("cascade", 24, "THE CASCADE", 3,           # for MI_API 4: EDIT says THROW, NOTE, RING (version 2, F1 2026-12-03; 3: softer drips, shorter tails, 2026-12-14)
     "Four streams fall down a cliff, each a voice, into nine bowls, each a note. A bowl sings while water falls into "
     "it. The knobs say how much flows in each stream; the keys push stones into the water to move it from bowl to "
     "bowl, and EDIT sets how far each stone throws it and the note the water knocks out of it. SPARKLE rings small "
     "bells, PLAY freezes the falls. Needs FM-ARCAVE with MI_API 4.", 4),
    ("moths", 25, "MOTH LANTERN", 3,           # for MI_API 4: EDIT says KIND, LIGHT, NOTE, CHORD; the swell in step with the light (3: shorter tails, 2026-12-14)
     "Sixteen lanterns in a cave, each a note, a sound and a chord. A moth sings while it flies in a lit lantern's "
     "light: the first takes the chord's first note, the next the next. Big moths sing low, small ones high, a bat "
     "scatters them. Needs FM-ARCAVE with MI_API 4.", 4),
]


def sealed(img):
    """the image with its size and its CRC-32 (of all but the CRC's own four bytes) written into its header"""
    b = bytearray(img)
    struct.pack_into("<I", b, 12, len(b))
    struct.pack_into("<I", b, 16, zlib.crc32(bytes(b[:16]) + bytes(b[20:])) & 0xFFFFFFFF)
    return bytes(b)


def as_file(img, rel):
    return sealed(img) + struct.pack(f"<{len(rel)}I", *rel) + struct.pack("<III", len(rel), RELOC, len(img))


def build_one(kind, name, mid, title, ver, api=None):
    import build as B                         # (tools/build.py: the toolchain's runner and the app's flags)
    folder, ext, sym, MAGIC, API, STATE_MAX, want = KINDS[kind]
    o = OUT / "machines" / f"{name}.o"
    for_api = [f"-D{'MM' if kind == 'machine' else 'MI'}_API={api}u"] if api else []
    B.tc("cc", *B.CFLAGS, "-fdata-sections", "-ffreestanding", "-DMM_MODULE=1", *for_api, "-Ifirmware/src", "-c",
         FW / folder / f"{name}.c", "-o", o)
    img = []
    for k, base in enumerate((BASE, BASE + MOVE)):
        ld = (FW / "machine.ld").read_text()
        if ld.count("ORIGIN = 0x02093000") != 1 or ld.count("LENGTH = 0xA000") != 1 or BASE != 0x02093000 or SLOT != 0xA000:
            raise SystemExit("machine.ld and mm.h disagree about the bank (MM_BASE, MM_SLOT)")
        (OUT / "machines" / f"machine_{k}.ld").write_text(ld.replace("ORIGIN = 0x02093000", f"ORIGIN = 0x{base:08X}"))
        elf, out = OUT / "machines" / f"{name}_{k}.elf", OUT / "machines" / f"{name}_{k}.bin"
        # (a call to anything outside the file fails the link here: nothing else is linked in)
        B.tc("pi32v2/bin/ld", "--gc-sections", "-e", f"{sym}{name}", "-T", OUT / "machines" / f"machine_{k}.ld", o, "-o", elf)
        for ln in B.tc("common/bin/objdump", "-h", elf).splitlines():
            f = ln.split()
            if len(f) > 3 and f[1].startswith((".data", ".sdata", ".bss", ".sbss")) and int(f[2], 16):
                raise SystemExit(f"{kind} {name}: {f[1]} of {int(f[2], 16)} B: a machine keeps no variables of its own "
                                 f"(its RAM is st, as large as its header's state says)")
        B.tc("common/bin/objcopy", "-O", "binary", "-j", ".machine", elf, out)
        img.append(out.read_bytes())
    b, m = img
    if len(b) > SLOT or len(b) < HEAD + 28 or struct.unpack_from("<I", b)[0] != MAGIC:
        raise SystemExit(f"{kind} {name}: {len(b)} B (a slot holds {SLOT}), or its header is not first")
    if len(m) != len(b) or len(b) % 4:
        raise SystemExit(f"{kind} {name}: linked elsewhere it is {len(m)} B, not {len(b)}")
    hapi, state, hid, hver = struct.unpack_from("<HHHH", b, 4)
    if not 0 < hapi <= API or (api and hapi != api) or hid != mid or hver != ver or not 0 < state <= STATE_MAX:
        raise SystemExit(f"{kind} {name}: its header says API {hapi}, number {hid}, version {hver}, {state} B of RAM; "
                         f"the catalogue (tools/mm_build.py) says number {mid}, version {ver}{f', API {api}' if api else ''}; "
                         f"API 1 to {API}, RAM up to {STATE_MAX}")
    rel, at = [], 0
    for i in range(len(b)):
        if i < at or b[i] == m[i]:
            continue
        lo = max(at, i - 3)
        for w in range(lo + (lo & 1), i + 1, 2):
            if w + 4 > len(b):
                continue
            x, y = struct.unpack_from("<I", b, w)[0], struct.unpack_from("<I", m, w)[0]
            if (y - x) & 0xFFFFFFFF == MOVE and BASE <= x < BASE + len(b):
                rel.append(w)
                at = w + 4
                break
        else:
            dis = [ln for ln in B.tc("common/bin/objdump", "-d", OUT / "machines" / f"{name}_0.elf").splitlines()
                   if (a := re.match(r"\s*([0-9a-f]+):", ln)) and abs(int(a[1], 16) - BASE - i) <= 12]
            raise SystemExit(f"{kind} {name}: the byte at {i:#x} moved, in no address inside the machine (one split "
                             f"across instructions?): it could only run in slot 0\n" + "\n".join(dis))
    # the header's own first addresses (a machine's name, help, sign, start, tick, draw; an instrument's three names and
    # four knobs) are among them, or it is not one
    if kind == "machine" and hapi >= 3 and b[HEAD + 3] & 4:   # (MMF_TUTOR: the lesson's address is the header's last)
        want = want | {HEAD + 4 + 4 * 6}
    if not want <= set(rel):
        raise SystemExit(f"{kind} {name}: its header's addresses are not all inside it ({sorted(want - set(rel))})")
    (OUT / "machines" / f"{name}.{ext}").write_bytes(as_file(b, rel))
    return len(b), len(rel), state, hapi


def twin_one(kind, name, mid, title, ver, api=None):
    """a header and no code: the browser game's (it has the machine built in)"""
    folder, ext, sym, MAGIC, API, STATE_MAX, want = KINDS[kind]
    b = struct.pack("<IHHHHII", MAGIC, api or API, 0, mid, ver, 0, 0) + title.encode()[:20].ljust(20, b"\0")
    (OUT / "machines" / f"{name}.{ext}").write_bytes(as_file(b, []))
    return len(b), api or API


def main():
    (OUT / "machines").mkdir(parents=True, exist_ok=True)
    tcdir = os.environ.get("JIELI_TOOLCHAIN", str(Path.home() / ".jieli" / "toolchain"))
    os.environ.setdefault("JIELI_TOOLCHAIN", tcdir)
    fm1 = "--browser-only" not in sys.argv and (Path(tcdir) / "pi32v2" / "bin" / "clang").exists()
    cats = {}
    for kind, entries in (("machine", MACHINES), ("instrument", INSTRUMENTS)):
        cat = cats[kind] = []
        for name, mid, title, ver, about, *more in entries:
            # (numbers 0 to 2: the three machines that were built in, CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM, whose bests
            # an old save keeps; machines only)
            if not re.fullmatch(r"[A-Z0-9 ']{1,20}", title) or not (16 <= mid < 32768 or kind == "machine" and mid < 3):
                raise SystemExit(f"{kind} {name}: a name of 1 to 20 capitals, a number from 16 up (a machine: or 0 to 2)")
            if fm1:
                n, nrel, state, api = build_one(kind, name, mid, title, ver, *more)
                print(f"{kind:<8} {name}: {n} B of a slot's {SLOT}, {nrel} addresses, {state} B of RAM, built for API {api}")
            else:
                n, api = twin_one(kind, name, mid, title, ver, *more)
                print(f"{kind:<8} {name}: for the browser game only ({n} B, no code: no FM-1 toolchain)")
            # ("api": the API this file needs; the page reads it from the file itself, this is for people and tools)
            cat.append({"id": mid, "name": title, "ver": ver, "api": api, "file": f"{name}.{KINDS[kind][1]}", "bytes": n, "fm1": fm1, "about": about})
    for name, mid, title, ver, about, *more in TEST_MACHINES if fm1 else []:
        n, nrel, state, api = build_one("machine", name, mid, title, ver, *more)
        print(f"test     {name}: {n} B, {nrel} addresses, {state} B of RAM, built for API {api} (in no catalogue)")
    (OUT / "machines" / "catalog.json").write_text(json.dumps(
        {"api": API, "slots": NSLOT, "slot": SLOT, "machines": cats["machine"],
         "iapi": I_API, "places": I_NSLOT, "instruments": cats["instrument"]}, indent=1) + "\n")
    print(f"machines {OUT / 'machines' / 'catalog.json'} ({len(cats['machine'])} machines, API {API}; "
          f"{len(cats['instrument'])} instruments, API {I_API})")
    return 0


if __name__ == "__main__":
    sys.exit(main())

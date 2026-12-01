#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""FM-ARCAVE's language packs (docs/LANGUAGES.md).

English is in the firmware (firmware/src/arcave/ac_text.h, TX_EN, and the first caption of each lesson step of the
four instruments); every other language is a file firmware/lang/<tag>.po, made into a pack the FM-1 keeps in flash.

    python3 tools/gen_lang.py              the packs (build/lang/<tag>.fmlang, build/lang/index.json) and their
                                           built-in copy for the browser and the host (firmware/gen/arcave_lang.h)
    python3 tools/gen_lang.py --update     firmware/lang/ids.txt and every .po file brought up to date with the English
                                           (new texts untranslated, texts whose English changed marked fuzzy)
    python3 tools/gen_lang.py --check      everything checked, nothing written: the texts' numbers, every .po file
                                           (its marks, its letters, its widths), the built-in copy up to date
    python3 tools/gen_lang.py --widths     each language's widest lines, for a translator
    python3 tools/gen_lang.py --new TAG NUMBER "OWN NAME"    a new language's .po file, every text untranslated
    python3 tools/gen_lang.py --selftest   the format read back as the firmware reads it: older, newer, damaged, cut
    python3 tools/gen_lang.py --qr         the languages card's QR code of the LANGUAGES page, for ac_lang.h
    python3 tools/gen_lang.py --testpacks DIR   (tests) German made for an older and a newer firmware, and a newer format
"""
import json
import re
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ARC = ROOT / "firmware" / "src" / "arcave"
LANG = ROOT / "firmware" / "lang"
IDS = LANG / "ids.txt"
GEN = ROOT / "firmware" / "gen" / "arcave_lang.h"
OUT = ROOT / "build" / "lang"

MAGIC = b"FMLP"
FORMAT = 1
HDR = 64
FIRMWARE = 1                             # the firmware a pack is made for: FM-ARCAVE (docs/PROFILE.md
                                         # section 3's list: 1 FM-ARCAVE, 2 GLOW THREAD, 3 THE LONG ROLL)
PB = b"\xEE\x80\x80"                     # the PLAY button in a line (ac_base.h PB); [PLAY] in a .po file
SCREEN = 240                             # AC_W
PLACE = 6 * 4096                         # the FM-1's language place (ac_lang.h LP_LEN)
MARKS = ["~", "@", "|", "\n", "[PLAY]"]  # what a translation keeps as many of as the English has ([PLAY] may move to
                                         # the line drawn with it: T_WAKE1 / T_WAKE2 in Turkish, so only a warning)
MARK_SAY = {"~": "a ~ (a name the game sets in)", "@": "an @ (the HOME button)", "[PLAY]": "a [PLAY] (the PLAY button)", "|": "a | (a new page or line)",
            "\n": "a \\n (a new line)"}

# ---------------------------------------------------------------- C sources
TOK = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:[^"\\\n]|\\.)*"|[{},=()\[\]]|[A-Za-z_]\w*|-?\d+|\s+|.', re.S)


def unesc(lit):
    b = lit[1:-1].encode("utf-8")
    out = bytearray()
    i = 0
    while i < len(b):
        c = b[i]
        if c != 0x5C:
            out.append(c); i += 1; continue
        n = chr(b[i + 1])
        if n == "n":
            out.append(10); i += 2
        elif n == "x":
            j = i + 2
            while j < len(b) and chr(b[j]) in "0123456789abcdefABCDEF":
                j += 1
            out.append(int(b[i + 2:j], 16) & 255); i = j
        elif n in "\"\\'":
            out.append(ord(n)); i += 2
        else:
            raise SystemExit(f"gen_lang: an escape \\{n} the tool does not read")
    return bytes(out)


def strexpr(tokens):
    """the bytes of a string expression: literals and PB, side by side"""
    v = b""
    for t in tokens:
        if t.startswith('"'):
            v += unesc(t)
        elif t == "PB":
            v += PB
        elif not (t.isspace() or t.startswith("/*") or t.startswith("//")):
            raise SystemExit(f"gen_lang: {t!r} in a text (only \"...\" and PB)")
    return v


def toks(s):
    return [m.group(0) for m in TOK.finditer(s)]


def text_source():
    """(names in the T_ list's order, {name: English bytes}) from ac_text.h"""
    src = (ARC / "ac_text.h").read_text(encoding="utf-8")
    m = re.search(r"enum\s*\{\s*T_LANG\b(.*?)\bT_N\b", src, re.S)
    if not m:
        raise SystemExit("gen_lang: no T_ list in ac_text.h")
    body = re.sub(r"/\*.*?\*/", "", "T_LANG" + m.group(1), flags=re.S)
    names = [x.strip() for x in body.split(",") if x.strip()]
    a = src.index("TX_EN[T_N] = {")
    a = src.index("{", a)
    depth = 0
    for i, t in enumerate(TOK.finditer(src[a:])):
        if t.group(0) == "{": depth += 1
        elif t.group(0) == "}":
            depth -= 1
            if depth == 0:
                b = a + t.end(); break
    inner = src[a + 1:b - 1]
    en = {}
    for e in re.finditer(r"\[(T_\w+)\]\s*=", inner):
        rest = inner[e.end():]
        tk = []
        for t in toks(rest):
            if t in (",", "}"):
                break
            if t == "[":
                break
            tk.append(t)
        en[e.group(1)] = strexpr(tk)
    missing = [n for n in names if n not in en]
    if missing:
        raise SystemExit(f"gen_lang: no English for {missing[:5]} in TX_EN")
    return names, en


SHARED_LESSONS = {"RT_SHARED": "EVERY INSTRUMENT", "RT_POOL": "THE POOL", "RT_LAUNCH": "THE LAUNCHER"}   # (ac_rtutor.h: not one instrument's)


def keyed_source():
    """[(context, salt, English bytes)] of the texts found by their English: the lessons' first captions and TRE("...").
    An instrument's own lesson is keyed by its name and the English (two instruments may say one sentence their own
    way); the lessons every instrument shares and TRE("...") by the English alone (ac_lang.h lp_key)"""
    out = []
    owner = {}
    for f in sorted(ARC.glob("*.h")):
        src = f.read_text(encoding="utf-8")
        for m in re.finditer(r'static const rdesc_t \w+ = \{\s*"([^"]+)"(.*?)\};', src, re.S):
            for a in re.findall(r"\b(\w+_LESSON)\b", m.group(2)):
                owner[a] = m.group(1)
    for f in sorted(ARC.glob("*.h")) + [ARC / "arcave.c"]:
        src = f.read_text(encoding="utf-8")
        for m in re.finditer(r"static const rt_step_t (\w+)\[\w*\]\s*=\s*\{", src):
            arr = m.group(1)
            k = 0
            depth = 1                            # 1: the array; 2: a step {ms, {captions}, fn}; 3: its captions
            cap, first = [], False
            for t in TOK.finditer(src[m.end():]):
                x = t.group(0)
                if x == "{":
                    depth += 1
                    if depth == 3:
                        cap, first = [], True
                    continue
                if x == "}":
                    if depth == 3 and first:
                        k += 1; out.append(lesson(arr, k, owner, cap)); first = False
                    depth -= 1
                    if depth == 0:
                        break
                    continue
                if depth == 3 and first:
                    if x == ",":
                        k += 1; out.append(lesson(arr, k, owner, cap)); first = False
                    else:
                        cap.append(x)
        for m in re.finditer(r"\bTRE\s*\(((?:\s*(?:\"(?:[^\"\\\n]|\\.)*\"|PB))+)\s*\)", src):
            out.append(("TRE", "", strexpr(toks(m.group(1)))))
    for n in item_names():                       # the gift shop's items, by their English (ac_shop.h: TRE(it->name);
        out.append((f"item: {n}", "", n.encode("utf-8")))   # docs/PROFILE.md, choice 6); one entry for a name on two shelves
    return out


def lesson(arr, k, owner, cap):
    if arr in SHARED_LESSONS:
        return (f"lesson: {SHARED_LESSONS[arr]} {k}", "", strexpr(cap))
    if arr not in owner:
        raise SystemExit(f"gen_lang: the lesson {arr} is no instrument's (no rdesc_t names it)")
    return (f"lesson: {owner[arr]} {k}", owner[arr], strexpr(cap))


def ident(ctx, english):
    """what a .po entry is known by: a text's name, a lesson step, or (TRE) its English"""
    return ctx if ctx.startswith("T_") or ctx.startswith("lesson:") else ("TRE", english)


def keyof(salt, english):
    return fnv((salt.encode("utf-8") + b"\x1f" if salt else b"") + english)


def item_names():
    src = (ARC / "ac_prof.h").read_text(encoding="utf-8")
    return [m.group(1) for m in re.finditer(r'\{\s*\w+\s*,\s*\d+\s*,\s*\d+\s*,\s*"([^"]+)"\s*\}', src)]


# ---------------------------------------------------------------- the font (firmware/gen/arcave_tab.h)
def font():
    src = (ROOT / "firmware" / "gen" / "arcave_tab.h").read_text(encoding="utf-8")
    cp = [int(x) for x in re.search(r"FNT_CP\[FNT_N\] = \{([^}]*)\}", src).group(1).split(",")]
    w = [int(x) for x in re.search(r"FNT_W\[FNT_N\] = \{([^}]*)\}", src).group(1).split(",")]
    return dict(zip(cp, w))


FONT = None


def glyph(c):
    """ac_base.h fnt_glyph: lower case drawn as capitals; None when the font has not got it"""
    global FONT
    if FONT is None:
        FONT = font()
    o = ord(c)
    if "a" <= c <= "z": o -= 32
    elif 0xE0 <= o <= 0xFE and o != 0xF7: o -= 32
    elif o == 0x153: o = 0x152
    return FONT.get(o)


def width(s, sc=1):
    """ac_base.h gtextw: the pixels of one line at text scale sc (the PLAY button: 11 at the smallest)"""
    w = 0
    s = s.replace("[PLAY]", "\uE000")
    for c in s:
        if c == "\uE000":
            w += (11 if sc == 1 else 22 + 4 * sc) + sc
        else:
            g = glyph(c)
            w += ((g if g is not None else glyph("?")) + 1) * sc
    return max(0, w - sc)


# ---------------------------------------------------------------- .po files
def pq(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("\t", "\\t") + '"'


def pu(s):
    out = []
    i = 0
    while i < len(s):
        c = s[i]
        if c == "\\":
            n = s[i + 1]
            out.append({"n": "\n", "t": "\t", '"': '"', "\\": "\\"}.get(n, n)); i += 2
        else:
            out.append(c); i += 1
    return "".join(out)


def po_read(path):
    """{'head': {field: value}, 'entries': [dict(ctx, id, str, fuzzy, notes, prev, obsolete)]}"""
    entries = []
    cur = {"notes": [], "flags": set(), "prev": None}
    key = None
    obsolete = False

    def flush():
        nonlocal cur, key
        if "id" in cur:
            cur["fuzzy"] = "fuzzy" in cur["flags"]
            entries.append(cur)
        cur = {"notes": [], "flags": set(), "prev": None}
        key = None

    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        obs = line.startswith("#~")
        if obs:
            line = line[2:].strip()
        if not line:
            flush(); continue
        if line.startswith("#."):
            cur["notes"].append(line[2:].strip()); continue
        if line.startswith("#,"):
            cur["flags"] |= {f.strip() for f in line[2:].split(",")}; continue
        if line.startswith("#| msgid"):
            cur["prev"] = pu(line[8:].strip()[1:-1]); continue
        if line.startswith("#") and not obs:
            continue
        m = re.match(r"(msgctxt|msgid|msgstr)\s+(\".*\")$", line)
        if m:
            if m.group(1) == "msgctxt" and "id" in cur:
                flush()
            key = {"msgctxt": "ctx", "msgid": "id", "msgstr": "str"}[m.group(1)]
            cur[key] = pu(m.group(2)[1:-1])
            cur["obsolete"] = obs
            continue
        if line.startswith('"') and key:
            cur[key] += pu(line[1:-1]); continue
        raise SystemExit(f"gen_lang: {path.name}: a line not read: {raw!r}")
    flush()
    head = {}
    rest = []
    for e in entries:
        if e["id"] == "" and not e.get("ctx"):
            for ln in e["str"].split("\n"):
                if ":" in ln:
                    k, v = ln.split(":", 1)
                    head[k.strip()] = v.strip()
        else:
            rest.append(e)
    return {"head": head, "entries": rest}


def notes_for(en):
    n = []
    if "~" in en: n.append("~ is a name the game sets in (the item bought). Keep it.")
    if "|" in en: n.append("| starts a new page of what is said (in a box: a new line). Keep as many.")
    if "@" in en: n.append("@ is the HOME button, drawn as a button. Keep it.")
    if "[PLAY]" in en: n.append("[PLAY] is the PLAY button, drawn in the line. Keep it.")
    if "\n" in en: n.append("\\n starts a new line. Keep as many.")
    return n


def po_write(path, head, entries):
    w = ['msgid ""\nmsgstr ""\n' + "".join(pq(f"{k}: {v}\n") + "\n" for k, v in head.items())]
    for e in entries:
        s = []
        for n in e.get("notes", []):
            s.append(f"#. {n}")
        flags = ["fuzzy"] if e.get("fuzzy") else []
        if flags:
            s.append("#, " + ", ".join(flags))
        if e.get("prev") is not None and e.get("fuzzy"):
            s.append("#| msgid " + pq(e["prev"]))
        pre = "#~ " if e.get("obsolete") else ""
        s.append(f"{pre}msgctxt {pq(e['ctx'])}")
        s.append(f"{pre}msgid {pq(e['id'])}")
        s.append(f"{pre}msgstr {pq(e['str'])}")
        w.append("\n".join(s) + "\n")
    path.write_text("\n".join(w), encoding="utf-8")


def show(b):
    return b.replace(PB, b"[PLAY]").decode("utf-8")


def raw(s):
    return s.replace("[PLAY]", "\uE000").encode("utf-8").replace("\uE000".encode("utf-8"), PB)


# ---------------------------------------------------------------- the sources, together
def sources():
    names, en = text_source()
    keyed = keyed_source()
    return names, en, keyed


def wanted(names, en, keyed):
    """every entry a .po file should have, in order: (ctx, English as shown in a .po file)"""
    out = [(n, show(en[n])) for n in names if not n.startswith("T_RETIRED")]
    seen = set()
    for ctx, salt, e in keyed:
        i = ident(ctx, show(e))
        if i in seen:
            continue
        seen.add(i)
        out.append((ctx, show(e)))
    return out


def languages():
    out = []
    for p in sorted(LANG.glob("*.po")):
        po = po_read(p)
        h = po["head"]
        try:
            num = int(h["X-FM-Arcave-Number"])
        except (KeyError, ValueError):
            raise SystemExit(f"gen_lang: {p.name}: no X-FM-Arcave-Number in its header")
        out.append({"path": p, "tag": h.get("Language", p.stem), "num": num, "name": h.get("X-FM-Arcave-Name", p.stem.upper()), "po": po})
    out.sort(key=lambda L: L["num"])
    return out


# ---------------------------------------------------------------- packs
def fnv(b):
    h = 0x811C9DC5
    for c in b:
        h = ((h ^ c) * 0x01000193) & 0xFFFFFFFF
    return h


def build(L, names, en, keyed, nid=None, fmt=FORMAT, fw=FIRMWARE):
    """a pack's bytes. nid: how many numbered texts it carries (tests: an older or newer firmware's); fw: the
    firmware it is for (tests: another firmware's)"""
    tr = {}
    for e in L["po"]["entries"]:
        if e.get("obsolete") or e.get("fuzzy") or not e["str"]:
            continue
        tr[ident(e["ctx"], e["id"])] = (e["id"], e["str"])
    nid = len(names) if nid is None else nid
    strings = bytearray()
    at = {}

    def put(s):
        b = raw(s)
        if b not in at:
            at[b] = len(strings); strings.extend(b + b"\0")
        return at[b]

    ids = []
    for i in range(nid):
        n = names[i] if i < len(names) else None
        s = tr.get(n, (None, None))[1] if n else ("N%d" % i)   # (short: the German pack is near its place's end)
        ids.append(0xFFFF if s is None else put(s))
    keys = {}
    for ctx, salt, e in keyed:
        x = tr.get(ident(ctx, show(e)))
        if x and raw(x[0]) == e:                 # (a translation of the English as it now is)
            h = keyof(salt, e)
            if h in keys and keys[h] != put(x[1]):
                raise SystemExit(f"gen_lang: {L['tag']}: two texts with the key {h:08x} ({ctx})")
            keys[h] = put(x[1])
    if len(strings) > 0xFFFE:
        raise SystemExit(f"gen_lang: {L['tag']}: the strings are over 64 KiB")
    ks = sorted(keys)
    body = struct.pack(f"<{nid}H", *ids)
    if len(body) % 4:
        body += b"\xFF\xFF"
    body += struct.pack(f"<{len(ks)}I", *ks) + struct.pack(f"<{len(ks)}H", *[keys[k] for k in ks])
    if len(body) % 4:
        body += b"\xFF\xFF"
    tagb = L["tag"].encode("ascii")[:8].ljust(8, b"\0")
    nameb = L["name"].encode("utf-8")
    if len(nameb) > 23:
        raise SystemExit(f"gen_lang: {L['tag']}: its own name is over 23 bytes")
    head = struct.pack("<4sIIBBHHH8s24sHH8s", MAGIC, 0, 0, fmt, L["num"], nid, len(ks), HDR, tagb, nameb.ljust(24, b"\0"),
                       len(names), fw, b"\0" * 8)
    assert len(head) == HDR
    pack = bytearray(head + body + strings)
    struct.pack_into("<I", pack, 8, len(pack))
    struct.pack_into("<I", pack, 4, zlib.crc32(bytes(pack[8:])) & 0xFFFFFFFF)
    return bytes(pack)


def read(pack, firmware_nid):
    """the firmware's reading of a pack (ac_lang.h lp_valid / lp_text / lp_key), for --selftest: None if refused"""
    if len(pack) < HDR or pack[:4] != MAGIC:
        return None
    crc, n, fmt, num, nid, nkey, hdr = struct.unpack_from("<IIBBHHH", pack, 4)
    if fmt != FORMAT or n > len(pack) or n > PLACE or n < hdr or hdr < HDR or (zlib.crc32(pack[8:n]) & 0xFFFFFFFF) != crc:
        return None
    if struct.unpack_from("<H", pack, 54)[0] != FIRMWARE:     # (another firmware's pack: its numbers mean other texts)
        return None
    o_ids = hdr
    o_keys = o_ids + 2 * nid + (2 if nid % 2 else 0)
    o_koff = o_keys + 4 * nkey
    o_str = o_koff + 2 * nkey + (2 if nkey % 2 else 0)

    def at(off):
        if off == 0xFFFF:
            return None
        e = pack.index(b"\0", o_str + off)
        return pack[o_str + off:e]

    def text(i):
        if i >= nid or i >= firmware_nid:
            return None
        return at(struct.unpack_from("<H", pack, o_ids + 2 * i)[0])

    def key(english, salt=""):
        h = keyof(salt, english)
        lo, hi = 0, nkey
        while lo < hi:
            m = (lo + hi) // 2
            k = struct.unpack_from("<I", pack, o_keys + 4 * m)[0]
            if k == h:
                return at(struct.unpack_from("<H", pack, o_koff + 2 * m)[0])
            if k < h: lo = m + 1
            else: hi = m
        return None

    return {"num": num, "text": text, "key": key}


def c_bytes(name, b):
    out = [f"static const uint8_t {name}[{len(b)}] = "]
    line = '"'
    for c in b:
        if 32 <= c < 127 and c not in (34, 92) and not (c == 63):
            line += chr(c)
        else:
            line += "\\%03o" % c
        if len(line) > 110:
            out.append("    " + line + '"'); line = '"'
    out.append("    " + line + '";')
    return "\n".join(out)


def gen_header(packs):
    w = ["/* SPDX-License-Identifier: GPL-3.0-only */",
         "/* FM-ARCAVE's language packs, built in: the browser game and the host tests (never the FM-1's image, ac_lang.h).",
         " * Written by tools/gen_lang.py from firmware/lang/<tag>.po: do not edit. */",
         f"#define LP_NBUILTIN {len(packs)}"]
    for L, b in packs:
        w.append(c_bytes(f"LP_{L['tag'].upper().replace('-', '_')}", b))
    w.append("static const uint8_t *const LP_BUILTIN[LP_NBUILTIN] = {" + ", ".join(f"LP_{L['tag'].upper().replace('-', '_')}" for L, _ in packs) + "};")
    return "\n".join(w) + "\n"


# ---------------------------------------------------------------- checks
def check_entry(tag, ctx, en, tr, names):
    """faults (they stop a build) and notes"""
    bad = []
    for m in MARKS:
        if en.count(m) != tr.count(m):
            bad.append(("WARN " if m == "[PLAY]" else "") + f"{tag} {ctx}: {en.count(m)} {MARK_SAY[m]} in the English, {tr.count(m)} in the translation")
    for c in set(tr.replace("[PLAY]", "")):
        if c not in "\n~@|" and glyph(c) is None:
            bad.append(f"{tag} {ctx}: the font has no {c!r} (U+{ord(c):04X})")
    if re.search(r"\[(?!PLAY\])", tr):
        bad.append(f"{tag} {ctx}: a [ that is not [PLAY]")
    longest = max(names, key=lambda s: width(s, 1)) if names else ""
    for word in re.split(r"[ \n|]", tr.replace("~", longest)):
        if width(word, 2) > SCREEN - 8:
            bad.append(f"{tag} {ctx}: the word {word!r} is wider than the screen at the middle text size ({width(word, 2)} px)")
    return bad


def ids_check(names):
    if not IDS.exists():
        return [f"{IDS.relative_to(ROOT)} is missing (gen_lang.py --update writes it)"]
    lock = [x.strip() for x in IDS.read_text().splitlines() if x.strip() and not x.startswith("#")]
    if names[:len(lock)] != lock:
        i = next(k for k in range(min(len(lock), len(names)) + 1) if k >= len(lock) or k >= len(names) or names[k] != lock[k])
        return [f"the T_ list in ac_text.h differs from {IDS.relative_to(ROOT)} at place {i} "
                f"({names[i] if i < len(names) else 'none'} where {lock[i] if i < len(lock) else 'none'} was): "
                f"texts are only ever added at the end of the list (docs/LANGUAGES.md)"]
    return []


def main(argv):
    if "--qr" in argv:
        print(qr_c(QR_URL), end="")
        return 0
    names, en, keyed = sources()
    want = wanted(names, en, keyed)
    if "--new" in argv:
        i = argv.index("--new")
        tag, num, name = argv[i + 1], int(argv[i + 2]), argv[i + 3]
        p = LANG / f"{tag}.po"
        taken = {L["num"]: L["tag"] for L in languages()}
        if p.exists() or num in taken or num < 1 or num > 254:
            raise SystemExit(f"gen_lang: {tag} exists, or the number {num} is taken ({taken}) or not 1-254")
        po_write(p, {"Language": tag, "Content-Type": "text/plain; charset=UTF-8", "X-FM-Arcave-Number": num, "X-FM-Arcave-Name": name},
                 [{"ctx": c, "id": e, "str": "", "notes": notes_for(e)} for c, e in want])
        print(f"{p.relative_to(ROOT)}: {len(want)} texts to translate")
        return 0
    if "--update" in argv:
        lock = [x.strip() for x in IDS.read_text().splitlines() if x.strip() and not x.startswith("#")] if IDS.exists() else []
        bad = ids_check(names) if lock else []
        if bad:
            raise SystemExit("gen_lang: " + bad[0])
        IDS.write_text("# The numbers of FM-ARCAVE's texts: a text's place in this list (from 0). Only ever add at the end:\n"
                       "# language packs made for one firmware are read by every later one (docs/LANGUAGES.md).\n"
                       + "\n".join(names) + "\n")
        for L in languages():
            old = {}
            byen = {}
            for e in L["po"]["entries"]:
                old[ident(e["ctx"], e["id"])] = e
                byen.setdefault(e["id"], e)
            out, used = [], set()
            for c, e in want:
                k = ident(c, e)
                o = old.get(k)
                if not o and not c.startswith("T_") and e in byen:   # (a lesson step moved: its English still known)
                    o = byen[e]; k = ident(o["ctx"], o["id"])
                ent = {"ctx": c, "id": e, "str": "", "notes": notes_for(e)}
                if o:
                    used.add(k)
                    ent["str"] = o["str"]
                    if o["id"] != e and o["str"]:
                        ent["fuzzy"] = True; ent["prev"] = o["id"]
                    elif o.get("fuzzy") and o["str"]:
                        ent["fuzzy"] = True; ent["prev"] = o.get("prev")
                out.append(ent)
            gone = [e for k, e in old.items() if k not in used and e["str"]]
            for e in gone:
                out.append({**e, "obsolete": True, "notes": [], "fuzzy": False})
            head = {"Language": L["tag"], "Content-Type": "text/plain; charset=UTF-8", "X-FM-Arcave-Number": L["num"], "X-FM-Arcave-Name": L["name"]}
            po_write(L["path"], head, out)
            todo = sum(1 for e in out if not e.get("obsolete") and (not e["str"] or e.get("fuzzy")))
            print(f"{L['path'].relative_to(ROOT)}: {len(want)} texts, {todo} to translate or look at" + (f", {len(gone)} no longer used" if gone else ""))
        return 0

    langs = languages()
    faults = ids_check(names)
    items = item_names()
    for L in langs:
        have = {ident(e["ctx"], e["id"]): e for e in L["po"]["entries"] if not e.get("obsolete")}
        stale = 0
        for c, e in want:
            x = have.get(ident(c, e))
            if not x or x["id"] != e:
                stale += 1; continue
            if x["str"] and not x.get("fuzzy"):
                faults += check_entry(L["tag"], c, e, x["str"], items)
        if stale:
            faults.append(f"{L['path'].relative_to(ROOT)}: {stale} texts are not as the English now is: gen_lang.py --update")
    warns = [f for f in faults if f.startswith("WARN ")]
    faults = [f for f in faults if not f.startswith("WARN ")]
    packs = [(L, build(L, names, en, keyed)) for L in langs]
    for L, b in packs:
        if len(b) > PLACE:
            faults.append(f"{L['tag']}: the pack is {len(b)} bytes, the FM-1's place {PLACE}")
    hdr = gen_header(packs)
    if "--widths" in argv:
        for L in langs:
            rows = []
            for e in L["po"]["entries"]:
                if e.get("obsolete") or not e["str"]:
                    continue
                for ln in e["str"].replace("~", max(items, key=lambda s: width(s))).replace("|", "\n").split("\n"):
                    rows.append((width(ln), e["ctx"], ln))
            rows.sort(reverse=True)
            print(f"{L['tag']} ({L['name']}): widest lines at the smallest size (the screen is {SCREEN} px; longer lines wrap):")
            for w, c, ln in rows[:5]:
                print(f"   {w:4} px  {c}: {ln[:70]}")
        return 0
    if "--selftest" in argv:
        return selftest(langs, names, en, keyed)
    if "--testpacks" in argv:                    # (tests/langs_test.mjs) German as made for an older and a newer firmware, a newer format,
                                                 # and for another firmware (GLOW THREAD)
        d = Path(argv[argv.index("--testpacks") + 1])
        d.mkdir(parents=True, exist_ok=True)
        L = next(x for x in langs if x["tag"] == "de")
        for name, kw in (("de-old", {"nid": len(names) - 10}), ("de-new", {"nid": len(names) + 25}), ("de-fmt2", {"fmt": FORMAT + 1}),
                         ("de-other", {"fw": FIRMWARE + 1})):
            (d / f"{name}.fmlang").write_bytes(build(L, names, en, keyed, **kw))
        print(f"gen_lang: test packs in {d}")
        return 0
    if "--check" in argv:
        if not GEN.exists() or GEN.read_text(encoding="utf-8") != hdr:
            faults.append(f"{GEN.relative_to(ROOT)} is not as the .po files make it: python3 tools/gen_lang.py")
        if qr_c(QR_URL) not in (ARC / "ac_lang.h").read_text(encoding="utf-8"):
            faults.append(f"ac_lang.h's LG_QR is not the QR code of {QR_URL}: python3 tools/gen_lang.py --qr")
        for f in faults:
            print("  FAIL", f)
        for f in warns:
            print("  note", f[5:])
        for L, b in packs:
            n = sum(1 for e in L["po"]["entries"] if not e.get("obsolete") and e["str"] and not e.get("fuzzy"))
            print(f"  ok   {L['tag']} {L['name']}: {n} of {len(want)} texts, pack {len(b)} B")
        print("gen_lang: " + ("faults" if faults else "all checked"))
        return 1 if faults else 0
    if faults:
        for f in faults:
            print("  FAIL", f)
        raise SystemExit("gen_lang: not written")
    OUT.mkdir(parents=True, exist_ok=True)
    index = {"format": FORMAT, "firmware": FIRMWARE, "texts": len(names), "place": PLACE, "packs": []}
    for L, b in packs:
        (OUT / f"{L['tag']}.fmlang").write_bytes(b)
        n = sum(1 for e in L["po"]["entries"] if not e.get("obsolete") and e["str"] and not e.get("fuzzy"))
        index["packs"].append({"number": L["num"], "tag": L["tag"], "name": L["name"], "file": f"{L['tag']}.fmlang", "firmware": FIRMWARE,
                               "bytes": len(b), "crc": "%08x" % (zlib.crc32(b) & 0xFFFFFFFF), "translated": n, "of": len(want)})
        print(f"{L['tag']:3} {L['name']:12} {len(b):6} B  {n}/{len(want)} texts")
    (OUT / "index.json").write_text(json.dumps(index, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
    if not GEN.exists() or GEN.read_text(encoding="utf-8") != hdr:
        GEN.write_text(hdr, encoding="utf-8")
        print(f"{GEN.relative_to(ROOT)} written")
    return 0


# ---------------------------------------------------------------- the languages card's QR code (ac_lang.h LG_QR)
# A QR code of the site's LANGUAGES page: byte mode, the smallest version (1-6) that holds it at level L, masked
# for the fewest penalty points (ISO/IEC 18004; the steps as in Project Nayuki's reference, MIT). The firmware keeps the
# result as a bitmap (a 32-bit word a row); --check fails if the bitmap in ac_lang.h is not this address's.
QR_URL = "https://mystic-arcave.github.io/FM-Arcave/languages/"
QR_EC = {1: (19, 7, 1), 2: (34, 10, 1), 3: (55, 15, 1), 4: (80, 20, 1), 5: (108, 26, 1), 6: (136, 18, 2)}   # L: data, ec a block, blocks
QR_ALIGN = {1: [], 2: [6, 18], 3: [6, 22], 4: [6, 26], 5: [6, 30], 6: [6, 34]}


def qr(text):
    data = text.encode("utf-8")
    ver = next(v for v in range(1, 7) if 4 + 8 + 8 * len(data) <= 8 * QR_EC[v][0])
    ndata, nec, nblk = QR_EC[ver]
    size = 17 + 4 * ver
    bits = [0, 1, 0, 0] + [(len(data) >> i) & 1 for i in range(7, -1, -1)]
    for b in data:
        bits += [(b >> i) & 1 for i in range(7, -1, -1)]
    bits += [0] * min(4, 8 * ndata - len(bits))
    bits += [0] * (-len(bits) % 8)
    cw = [int("".join(map(str, bits[i:i + 8])), 2) for i in range(0, len(bits), 8)]
    pad = 0xEC
    while len(cw) < ndata:
        cw.append(pad); pad ^= 0xEC ^ 0x11

    def mul(x, y):
        z = 0
        for i in range(7, -1, -1):
            z = (z << 1) ^ ((z >> 7) * 0x11D)
            z ^= ((y >> i) & 1) * x
        return z & 0xFF
    div = [0] * (nec - 1) + [1]
    root = 1
    for _ in range(nec):
        for j in range(nec):
            div[j] = mul(div[j], root)
            if j + 1 < nec:
                div[j] ^= div[j + 1]
        root = mul(root, 2)

    def ecc(block):
        r = [0] * nec
        for b in block:
            f = b ^ r[0]
            r = r[1:] + [0]
            for j in range(nec):
                r[j] ^= mul(div[j], f)
        return r
    per = ndata // nblk
    blocks = [cw[i * per:(i + 1) * per] for i in range(nblk)]
    eccs = [ecc(b) for b in blocks]
    seq = [b[i] for i in range(per) for b in blocks] + [e[i] for i in range(nec) for e in eccs]
    m = [[0] * size for _ in range(size)]
    fn = [[False] * size for _ in range(size)]

    def setf(x, y, d):
        m[y][x] = 1 if d else 0; fn[y][x] = True
    for i in range(size):
        setf(6, i, i % 2 == 0); setf(i, 6, i % 2 == 0)
    for cx, cy in ((3, 3), (size - 4, 3), (3, size - 4)):
        for dy in range(-4, 5):
            for dx in range(-4, 5):
                x, y = cx + dx, cy + dy
                if 0 <= x < size and 0 <= y < size:
                    setf(x, y, max(abs(dx), abs(dy)) not in (2, 4))
    al = QR_ALIGN[ver]
    for i in al:
        for j in al:
            if (i, j) in ((6, 6), (6, al[-1]), (al[-1], 6)):
                continue
            for dy in range(-2, 3):
                for dx in range(-2, 3):
                    setf(i + dx, j + dy, max(abs(dx), abs(dy)) != 1)

    def fmt(mask):
        d = 1 << 3 | mask                        # level L: 01
        r = d
        for _ in range(10):
            r = (r << 1) ^ ((r >> 9) * 0x537)
        b = (d << 10 | r) ^ 0x5412
        g = lambda i: (b >> i) & 1
        for i in range(6): setf(8, i, g(i))
        setf(8, 7, g(6)); setf(8, 8, g(7)); setf(7, 8, g(8))
        for i in range(9, 15): setf(14 - i, 8, g(i))
        for i in range(8): setf(size - 1 - i, 8, g(i))
        for i in range(8, 15): setf(8, size - 15 + i, g(i))
        setf(8, size - 8, True)
    fmt(0)
    i = 0
    allbits = [(b >> (7 - k)) & 1 for b in seq for k in range(8)]
    right = size - 1
    while right >= 1:
        if right == 6:
            right = 5
        for vert in range(size):
            for j in range(2):
                x = right - j
                y = size - 1 - vert if ((right + 1) & 2) == 0 else vert
                if not fn[y][x]:
                    m[y][x] = allbits[i] if i < len(allbits) else 0
                    i += 1
        right -= 2
    MASKS = [lambda x, y: (x + y) % 2 == 0, lambda x, y: y % 2 == 0, lambda x, y: x % 3 == 0, lambda x, y: (x + y) % 3 == 0,
             lambda x, y: (x // 3 + y // 2) % 2 == 0, lambda x, y: x * y % 2 + x * y % 3 == 0,
             lambda x, y: (x * y % 2 + x * y % 3) % 2 == 0, lambda x, y: ((x + y) % 2 + x * y % 3) % 2 == 0]

    def masked(k):
        out = [row[:] for row in m]
        for y in range(size):
            for x in range(size):
                if not fn[y][x] and MASKS[k](x, y):
                    out[y][x] ^= 1
        return out

    def penalty(a):
        p = 0
        for lines in (a, [list(c) for c in zip(*a)]):
            for row in lines:
                run = 1
                for k in range(1, size + 1):
                    if k < size and row[k] == row[k - 1]:
                        run += 1
                    else:
                        if run >= 5: p += run - 2
                        run = 1
                s = "".join(map(str, row))
                p += 40 * (s.count("10111010000") + s.count("00001011101"))
        for y in range(size - 1):
            for x in range(size - 1):
                if a[y][x] == a[y][x + 1] == a[y + 1][x] == a[y + 1][x + 1]:
                    p += 3
        dark = sum(map(sum, a))
        p += 10 * (abs(dark * 20 - size * size * 10) // (size * size))
        return p
    best = None
    for k in range(8):
        fmt(k)
        a = masked(k)
        sc = penalty(a)
        if best is None or sc < best[0]:
            best = (sc, k, a)
    fmt(best[1])
    return masked(best[1])


def qr_c(text):
    q = qr(text)
    rows = [sum(1 << x for x in range(len(r)) if r[x]) for r in q]
    return (f"#define LG_QR_N {len(q)}\nstatic const uint32_t LG_QR[LG_QR_N] = {{   /* {text}: a row a word, bit x the module x"
            f" (tools/gen_lang.py --qr) */\n    " + ", ".join(f"0x{r:08X}u" for r in rows) + "};\n")


def selftest(langs, names, en, keyed):
    ok = True

    def say(cond, what):
        nonlocal ok
        print(("  ok   " if cond else "  FAIL ") + what)
        ok = ok and cond

    L = langs[0]
    b = build(L, names, en, keyed)
    r = read(b, len(names))
    tr = {e["ctx"]: e["str"] for e in L["po"]["entries"] if e["ctx"].startswith("T_") and e["str"] and not e.get("fuzzy")}
    i = names.index("T_LANG")
    say(r is not None and r["text"](i) == raw(tr["T_LANG"]), f"{L['tag']}: read back, T_LANG is {tr['T_LANG']}")
    k = next(((s, e) for c, s, e in keyed if s), None)
    if k:
        say(r["key"](k[1], k[0]) is not None, f"{L['tag']}: a lesson's caption found by its instrument and its English")
        say(r["key"](k[1] + b"!", k[0]) is None, f"{L['tag']}: an English it has not got: not found (the English shows)")
    old = read(build(L, names, en, keyed, nid=len(names) - 10), len(names))
    say(old is not None and old["text"](len(names) - 1) is None and old["text"](i) == raw(tr["T_LANG"]),
        "a pack for an older firmware (10 texts fewer): its texts read, the newer ones not there (English)")
    new = read(build(L, names, en, keyed, nid=len(names) + 25), len(names))
    say(new is not None and new["text"](i) == raw(tr["T_LANG"]) and new["text"](len(names) + 3) is None,
        "a pack for a newer firmware (25 texts more): read, the texts this firmware does not know never asked for")
    say(read(build(L, names, en, keyed, fmt=FORMAT + 1), len(names)) is None, "a pack of a newer format: refused")
    say(read(build(L, names, en, keyed, fw=FIRMWARE + 1), len(names)) is None, "another firmware's pack (GLOW THREAD's): refused")
    say(read(build(L, names, en, keyed, fw=0), len(names)) is None, "a pack with no firmware number: refused")
    d = bytearray(b); d[len(d) // 2] ^= 0x20
    say(read(bytes(d), len(names)) is None, "a byte changed on the way: refused")
    say(read(b[:len(b) // 2], len(names)) is None, "a pack cut off halfway: refused")
    say(read(b"\xFF" * HDR + b[HDR:], len(names)) is None, "a pack with no header (cut off before the last write): refused")
    for L in langs:
        b = build(L, names, en, keyed)
        say(len(b) <= PLACE, f"{L['tag']}: {len(b)} B, fits the FM-1's place of {PLACE}")
    print("gen_lang selftest: " + ("all passed" if ok else "FAILED"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

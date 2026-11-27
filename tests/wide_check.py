# SPDX-License-Identifier: GPL-3.0-only
# The wide check (docs/WIDE.md): one script played at margin 0 and in the wide build at margin M must be the same game.
#   python3 tests/wide_check.py build/host/NAME M
# reads what tests/run_arcave.sh (WIDE=M) left: NAME-<ms>.ppm and NAME.m0.out, NAME.wav (margin 0); NAME-wide-<ms>.ppm,
# NAME-wide.out, NAME-wide.wav (margin M). Rule 1: every screen's middle 240 columns are the margin-0 screen, pixel for
# pixel. Rule 2: the logs are the same line for line (the MIDI out, every save with the sum of its bytes, the game's own
# lines), and so is the sound. Says what differs first, and exits 1.
import glob
import os
import re
import sys


def ppm(path):
    with open(path, "rb") as f:
        data = f.read()
    m = re.match(rb"P6\s+(\d+)\s+(\d+)\s+255\s", data)
    if not m:
        raise SystemExit(f"wide check: {path} is not a P6 picture")
    w, h = int(m.group(1)), int(m.group(2))
    return w, h, data[m.end():]


def log(path, name):
    try:
        lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    except OSError:
        return None
    out = []
    for ln in lines:
        if "screen ->" in ln or "wide picture:" in ln:
            continue
        out.append(ln.replace(name + "-wide", name))
    return out


def main():
    base, m = sys.argv[1], int(sys.argv[2])
    name = os.path.basename(base)
    bad = []
    shots = sorted(glob.glob(glob.escape(base) + "-[0-9]*.ppm"))
    for p in shots:
        ms = p[len(base) + 1:-4]
        q = f"{base}-wide-{ms}.ppm"
        if not os.path.exists(q):
            bad.append(f"no wide screen at {ms} ms")
            continue
        w0, h0, a = ppm(p)
        w1, h1, b = ppm(q)
        if (w0, h0) != (240, 240) or (w1, h1) != (240 + 2 * m, 240):
            bad.append(f"{ms} ms: sizes {w0}x{h0} and {w1}x{h1}")
            continue
        for y in range(240):
            ra = a[y * 720:(y + 1) * 720]
            rb = b[(y * w1 + m) * 3:(y * w1 + m) * 3 + 720]
            if ra != rb:
                x = next(i for i in range(240) if ra[i * 3:i * 3 + 3] != rb[i * 3:i * 3 + 3])
                bad.append(f"rule 1: the screen at {ms} ms differs in its middle first at x {x}, y {y}"
                           f" ({ra[x * 3:x * 3 + 3].hex()} at margin 0, {rb[x * 3:x * 3 + 3].hex()} at margin {m})")
                break
    extra = sorted(glob.glob(glob.escape(base) + "-wide-[0-9]*.ppm"))
    if len(extra) != len(shots):
        bad.append(f"{len(shots)} screens at margin 0, {len(extra)} at margin {m}")
    l0, l1 = log(base + ".m0.out", name), log(base + "-wide.out", name)
    if l0 is None or l1 is None:
        bad.append("a log is missing")
    elif l0 != l1:
        i = next((k for k in range(min(len(l0), len(l1))) if l0[k] != l1[k]), min(len(l0), len(l1)))
        a = l0[i] if i < len(l0) else "(the end)"
        b = l1[i] if i < len(l1) else "(the end)"
        bad.append(f"rule 2: the logs part at line {i + 1}: margin 0 says {a!r}, margin {m} says {b!r}")
    try:
        if open(base + ".wav", "rb").read() != open(base + "-wide.wav", "rb").read():
            bad.append("rule 2: the sound differs")
    except OSError:
        bad.append("a sound file is missing")
    if bad:
        print(f"wide check FAILED ({name}, margin {m}):")
        for b in bad[:6]:
            print("   " + b)
        sys.exit(1)
    print(f"wide check: {len(shots)} screens' middles, the log and the sound the same at margin 0 and {m}")


main()

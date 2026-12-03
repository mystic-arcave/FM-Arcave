# SPDX-License-Identifier: GPL-3.0-only
"""The music room Hat's QR code of the manual online, as the screen shows it (R1, 2026-12-03): a screenshot of the MORE
QUESTIONS? topic's second page (tests/scripts/roomhat.txt) read back module by module and held to the code
tools/gen_lang.py makes of QR_MANUAL (the same encoder as the languages card's; ac_rhat.h RH_QR is checked against it
by gen_lang.py --check).
   python3 tests/roomhat_qr.py build/host/roomhat-14325.ppm   -> PASS / FAIL; exits 1 on FAIL"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import gen_lang  # noqa: E402

raw = Path(sys.argv[1] if len(sys.argv) > 1 else "build/host/roomhat-14325.ppm").read_bytes()
parts = raw.split(b"\n", 3)                       # P6, "w h maxval" or w h / maxval: the host writes "P6 240 240 255\n"
head = raw[:raw.index(b"\n")].split() if raw.startswith(b"P6 ") else None
if head:
    W, H = int(head[1]), int(head[2]); px = raw[raw.index(b"\n") + 1:]
else:
    W, H = map(int, parts[1].split()); px = parts[3]
white = lambda x, y: px[3 * (y * W + x):3 * (y * W + x) + 3] == b"\xff\xff\xff"
# the quiet zone: the widest run of white on a row, and the rows it holds on
best = (0, 0, 0)
for y in range(H):
    x = 0
    while x < W:
        if white(x, y):
            s = x
            while x < W and white(x, y): x += 1
            if x - s > best[0]: best = (x - s, s, y)
        x += 1
w, x0, y0 = best
q = gen_lang.qr(gen_lang.QR_MANUAL)
n = len(q)
m = w // (n + 4)
ok = m >= 2 and w == (n + 4) * m
bad = 0
if ok:
    for y in range(n):
        for x in range(n):
            cx, cy = x0 + (x + 2) * m + m // 2, y0 + (y + 2) * m + m // 2
            if (not white(cx, cy)) != bool(q[y][x]): bad += 1
ok = ok and bad == 0
print(("PASS" if ok else "FAIL") + f"  the Hat's QR code on the screen: {n}x{n} modules of {m} px at ({x0}, {y0}), {bad} unlike {gen_lang.QR_MANUAL}")
sys.exit(0 if ok else 1)

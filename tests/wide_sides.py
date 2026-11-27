# SPDX-License-Identifier: GPL-3.0-only
# What a screen shows at its sides in the wide build (docs/WIDE.md, "The machines"):
#   python3 tests/wide_sides.py build/host/NAME-wide M plain|drawn MS...
# reads NAME-wide-<ms>.ppm (240 + 2 * M wide) for each MS. plain: each side of each screen is one colour all over (a
# loaded machine built before MM_REV 2 is kept to the 240 columns, its sides its background); drawn: no screen's sides
# are one colour (the machine draws them). Says which screen does not, and exits 1.
import re
import sys


def ppm(path):
    with open(path, "rb") as f:
        data = f.read()
    m = re.match(rb"P6\s+(\d+)\s+(\d+)\s+255\s", data)
    if not m:
        raise SystemExit(f"wide sides: {path} is not a P6 picture")
    return int(m.group(1)), int(m.group(2)), data[m.end():]


def main():
    base, m, want, shots = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4:]
    bad = []
    for ms in shots:
        path = f"{base}-{ms}.ppm"
        try:
            w, h, px = ppm(path)
        except OSError:
            raise SystemExit(f"wide sides: no screen {path}")
        if w != 240 + 2 * m:
            raise SystemExit(f"wide sides: {path} is {w} wide, not {240 + 2 * m}")
        for name, x0 in (("left", 0), ("right", m + 240)):
            cols = set()
            for y in range(h):
                row = px[(y * w + x0) * 3:(y * w + x0 + m) * 3]
                cols.update(row[i:i + 3] for i in range(0, len(row), 3))
                if len(cols) > 1:
                    break
            plain = len(cols) == 1
            if want == "plain" and not plain:
                bad.append(f"{ms} ms: its {name} side is not one colour")
            if want == "drawn" and plain:
                bad.append(f"{ms} ms: its {name} side is one colour all over")
    if bad:
        print("wide sides: " + "; ".join(bad))
        sys.exit(1)
    print(f"wide sides: {len(shots)} screens, every side {want}")


main()

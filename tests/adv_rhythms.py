#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F8 stage 5: every rhythm the game lays, compared with its line in docs/ADVANCED.md's table.

    python3 tests/adv_rhythms.py build/host/rhytest.log

The log is the host build's RHYTEST dump (ac_adv.h rh_test): each rhythm laid in a bar of its own, on the KIT and on
track 1, one line each: "rh NAME|kit|STEPS|BAR TICKS: hit@tick/step ticks/velocity ...". The table is read here on its
own, without the game's numbers: a row of x and . is one lane; D T rows two (the low hit, the high one); "2 + 3" the
group starts; a tala's "4 + 4: clap, wave" its claps and its waves. Only the rows checked by two sources are built
(Ben, 2026-11-30: "Leave them out"); the others must not be in the game.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def table():
    rows, sect = {}, False
    for line in (ROOT / "docs" / "ADVANCED.md").read_text().splitlines():
        if line.startswith("| from | rhythm |"):
            sect = True
            continue
        if sect and not line.startswith("|"):
            break
        if not sect or line.startswith("|---"):
            continue
        c = [x.strip() for x in line.strip("|").split("|")]
        name, n, cyc, checked = c[1], int(c[2]), c[3], c[4]
        rows[name] = (n, cyc, checked.startswith("two sources"))
    return rows


def lanes(n, cyc):
    """the lanes a table row says, as sets of steps; and all of them together"""
    m = re.match(r"`([^`]*)`", cyc)
    if m and set(m.group(1)) <= set("x."):
        s = m.group(1)
        assert len(s) == n, (cyc, n)
        return [{i for i, ch in enumerate(s) if ch == "x"}]
    if m:                                        # D T . T ...: the low strokes, the high ones
        s = m.group(1).split()
        assert len(s) == n, (cyc, n)
        return [{i for i, ch in enumerate(s) if ch == "D"}, {i for i, ch in enumerate(s) if ch == "T"}]
    groups = [int(g) for g in re.match(r"([0-9+ ]+)", cyc).group(1).split("+")]
    assert sum(groups) == n, (cyc, n)
    starts = [sum(groups[:k]) for k in range(len(groups))]
    if ":" in cyc:                               # a tala: claps and waves on its groups' starts
        how = [w.strip() for w in cyc.split(":", 1)[1].split(",")]
        assert len(how) == len(groups), cyc
        return [{st for st, h in zip(starts, how) if h == "clap"}, {st for st, h in zip(starts, how) if h == "wave"}]
    return [set(starts)]


def main():
    log = Path(sys.argv[1] if len(sys.argv) > 1 else ROOT / "build" / "host" / "rhytest.log").read_text()
    got = {}
    for line in log.splitlines():
        m = re.match(r"rh (.+)\|(kit|track)\|(\d+)\|(\d+):(.*)$", line)
        if m:
            got[(m.group(1), m.group(2))] = (int(m.group(3)), int(m.group(4)),
                                             [tuple(int(v) for v in re.split("[@/]", w)) for w in m.group(5).split()])
    rows, bad = table(), []
    built = {k[0] for k in got}
    want = {k for k, v in rows.items() if v[2]}
    if built != want:
        bad.append(f"built {sorted(built - want)} not confirmed, confirmed {sorted(want - built)} not built")
    for name in sorted(want & built):
        n, cyc, _ = rows[name]
        exp = lanes(n, cyc)
        for kind in ("kit", "track"):
            gn, bt, notes = got[(name, kind)]
            rt = notes[0][2] if notes else 1
            if gn != n or bt != n * rt:
                bad.append(f"{name} {kind}: {gn} steps in a bar of {bt} ticks, the table says {n}")
            if any(tk % rt for _, tk, _, _ in notes):
                bad.append(f"{name} {kind}: a note off its step")
            if kind == "kit":
                by = {}
                for h, tk, _, _ in notes:
                    by.setdefault(h, set()).add(tk // rt)
                if sorted(map(sorted, by.values())) != sorted(map(sorted, [e for e in exp if e])):
                    bad.append(f"{name} on the KIT: {sorted(map(sorted, by.values()))}, the table: {sorted(map(sorted, exp))}")
            else:
                steps = sorted(tk // rt for _, tk, _, _ in notes)
                if steps != sorted(set().union(*exp)):
                    bad.append(f"{name} on a track: {steps}, the table: {sorted(set().union(*exp))}")
    for b in bad:
        print("adv_rhythms:", b)
    print(f"adv_rhythms: {len(want & built)} rhythms against the table, {'all as it says' if not bad else str(len(bad)) + ' wrong'}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

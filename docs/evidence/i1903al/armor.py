#!/usr/bin/env python3
"""Armor vs key level: the players' melee swings (ability 1) on one creature, amount / unmitigatedAmount per hit.

  armor.py UNITS.json [UNITS.json ...]

Hits with an absorb are left out (the absorbed part is in neither the armor nor the amount). Per creature and run: the
median ratio of the hits; then the ratio's spread over key levels. A constant ratio means armor does not scale with the
key; a ratio falling with the key means armor grows with it.
"""
import json
import statistics
import sys
from collections import defaultdict

NAMES = {241874: "Frostfang", 241813: "Thornclaw Gatherer", 246404: "Nalorakk"}


def main():
    runs = [r for f in sys.argv[1:] for r in json.load(open(f))]
    per = defaultdict(dict)
    for run in runs:
        if not run.get("armor"):
            continue
        by = defaultdict(list)
        for gid, amount, unmit, absorbed, hit in run["armor"]:
            if absorbed or not unmit:
                continue
            by[gid].append(amount / unmit)
        for gid, v in by.items():
            if len(v) >= 10:
                per[gid][(run["key"], run["code"])] = (statistics.median(v), len(v))
    print("creature\tkey\treport\thits\tmedian amount/unmitigated")
    for gid, rows in per.items():
        for (k, code), (m, n) in sorted(rows.items()):
            print("%s\t+%d\t%s\t%d\t%.3f" % (NAMES.get(gid, gid), k, code, n, m))
    print()
    print("creature\truns\tkeys\tratio min\tmedian\tmax\tlow keys (+2..+9) median\thigh keys (+16..) median")
    for gid, rows in per.items():
        v = [m for m, _ in rows.values()]
        lo = [m for (k, _), (m, _) in rows.items() if k <= 9]
        hi = [m for (k, _), (m, _) in rows.items() if k >= 16]
        keys = sorted(k for k, _ in rows)
        print("%s\t%d\t+%d..+%d\t%.3f\t%.3f\t%.3f\t%s\t%s" % (
            NAMES.get(gid, gid), len(v), keys[0], keys[-1], min(v), statistics.median(v), max(v),
            "%.3f" % statistics.median(lo) if lo else "-", "%.3f" % statistics.median(hi) if hi else "-"))


if __name__ == "__main__":
    main()

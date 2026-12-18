#!/usr/bin/env python3
"""Per-class table of fight walks from the `fight_walk` lines of Bots.log.

usage: walk_table.py LOG [--map M] [--label L]   (LOG: a file of `Bot '...' fight_walk ...` lines, '-' for stdin)

A row per class: walks of 10 yd or more, the walks that had a movement ability ready and left it unused (count and
share), the walks that used one, total walk seconds and yards, and the abilities most often left unused.
"""
import argparse
import collections
import re
import sys

CLASSES = {1: "Warrior", 2: "Paladin", 3: "Hunter", 4: "Rogue", 5: "Priest", 6: "DeathKnight", 7: "Shaman",
           8: "Mage", 9: "Warlock", 10: "Monk", 11: "Druid", 12: "DemonHunter", 13: "Evoker"}
LINE = re.compile(r"Bot '(?P<bot>[^']+)' fight_walk class (?P<cls>\d+) spec (?P<spec>.+?) role (?P<role>\S+) why (?P<why>\S+) "
                  r"yd (?P<yd>[\d.]+) s (?P<s>[\d.]+) ready_unused \[(?P<unused>[^\]]*)\] used \[(?P<used>[^\]]*)\] "
                  r"end (?P<end>\S+) map (?P<map>\d+)")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("log")
    ap.add_argument("--map", type=int, action="append")
    ap.add_argument("--label", default="")
    a = ap.parse_args()
    src = sys.stdin if a.log == "-" else open(a.log, encoding="utf-8", errors="replace")
    rows = collections.defaultdict(lambda: {"walks": 0, "unused": 0, "used": 0, "s": 0.0, "yd": 0.0,
                                            "names": collections.Counter(), "why": collections.Counter()})
    for line in src:
        m = LINE.search(line)
        if not m or (a.map and int(m["map"]) not in a.map):
            continue
        r = rows[CLASSES.get(int(m["cls"]), m["cls"])]
        r["walks"] += 1
        r["s"] += float(m["s"])
        r["yd"] += float(m["yd"])
        r["why"][m["why"]] += 1
        if m["unused"]:
            r["unused"] += 1
            r["names"].update(m["unused"].split(","))
        if m["used"]:
            r["used"] += 1
    tot = {"walks": 0, "unused": 0, "used": 0, "s": 0.0, "yd": 0.0}
    print(f"## {a.label}\n")
    print("| class | walks >=10 yd | ready and unused | share | used one | walk s | walk yd | most left unused |")
    print("|---|---|---|---|---|---|---|---|")
    for cls in sorted(rows):
        r = rows[cls]
        for k in tot:
            tot[k] += r[k]
        top = ", ".join(f"{n} {c}" for n, c in r["names"].most_common(3))
        print(f"| {cls} | {r['walks']} | {r['unused']} | {100.0 * r['unused'] / r['walks']:.0f}% | {r['used']} | {r['s']:.0f} | {r['yd']:.0f} | {top} |")
    if tot["walks"]:
        print(f"| all | {tot['walks']} | {tot['unused']} | {100.0 * tot['unused'] / tot['walks']:.0f}% | {tot['used']} | {tot['s']:.0f} | {tot['yd']:.0f} | |")


if __name__ == "__main__":
    main()

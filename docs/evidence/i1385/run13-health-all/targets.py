#!/usr/bin/env python3
"""Retail health target per (our entry, DifficultyID) for The Venomous Abyss (map 3004).

Reads docs/evidence/i1385/retail-health/{retail-health,flex-fit}.tsv and writes targets.tsv:
our_entry retail_entry name kind difficulty_id target source
Normal (14) and Heroic (15) targets are the flex base at 10 players; Raid Finder (17) and Mythic (16)
are the fixed-size readings (median over sizes and reports).
"""
import csv
import statistics
import sys
from collections import defaultdict
from pathlib import Path

RETAIL = Path(sys.argv[1])
OUT = Path(sys.argv[2])
WCL_TO_DIFF = {1: 17, 3: 14, 4: 15, 5: 16}
FLEX = 0.105
# retail entry -> our entries that take its numbers
ENTRY_MAP = {257758: [268956, 257758], 259181: [259181, 266403]}


def rows(name):
    with open(RETAIL / name, newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


health = rows("retail-health.tsv")
fit = {(int(r["entry"]), int(r["wcl_difficulty"])): r for r in rows("flex-fit.tsv")}

readings = defaultdict(list)
meta = {}
for r in health:
    e, d = int(r["entry"]), int(r["wcl_difficulty"])
    readings[(e, d)].append((int(r["size"]), int(r["max_health"]), int(r["samples"])))
    meta[e] = (r["name"], r["kind"])

out = []
for (e, d), vals in sorted(readings.items()):
    diff = WCL_TO_DIFF[d]
    if d in (3, 4):
        f = fit.get((e, d))
        if f:
            target, source = float(f["health_at_10"]), "flex-fit health_at_10"
        else:
            bases = [h / (1 + FLEX * (max(n, 10) - 10)) for n, h, _ in vals]
            target, source = statistics.median(bases), "single size, base = health / factor(size)"
    else:
        flat = [h for _, h, s in vals for _ in range(s)]
        target, source = statistics.median(flat), "median of fixed-size readings"
    for ours in ENTRY_MAP.get(e, [e]):
        out.append((ours, e, meta[e][0], meta[e][1], diff, round(target), source))

with open(OUT, "w") as f:
    f.write("our_entry\tretail_entry\tname\tkind\tdifficulty_id\ttarget\tsource\n")
    for row in out:
        f.write("\t".join(map(str, row)) + "\n")
print(f"{len(out)} targets", file=sys.stderr)

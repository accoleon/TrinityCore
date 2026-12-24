#!/usr/bin/env python3
"""Leaves one spawn of each creature that exists once, though its reference page lists many map points of its way: the spawn nearest
to its quest's map point, else the first.  usage: single.py <sql file> <poi.tsv or -> <entry>..."""
import csv, math, re, sys
path, poi, entries = sys.argv[1], sys.argv[2], set(sys.argv[3:])
points = {}
if poi != "-":
    for r in csv.DictReader(open(poi), delimiter="\t"):
        points.setdefault(r["ObjectID"], []).append((float(r["X"]), float(r["Y"])))
lines = open(path).read().split("\n")
row = re.compile(r"^\((999\d{5}),(\d+),\d+,[^,]+,([-\d.]+),([-\d.]+),")
found = {}
for i, line in enumerate(lines):
    m = row.match(line)
    if m and m[2] in entries:
        found.setdefault(m[2], []).append((i, float(m[3]), float(m[4])))
drop = set()
for entry, spawns in found.items():
    at = points.get(entry)
    keep = min(spawns, key=lambda s: min(math.dist(s[1:], p) for p in at)) if at else spawns[0]
    drop |= {s[0] for s in spawns if s is not keep}
    print(entry, "spawns", len(spawns), "kept", keep[1:], "yd to the quest's point", round(min(math.dist(keep[1:], p) for p in at)) if at else "-")
out = []
for i, line in enumerate(lines):
    if i in drop:
        if line.endswith(";"):
            out[-1] = out[-1].rstrip(",") + ";"
        continue
    out.append(line)
open(path, "w").write("\n".join(out))

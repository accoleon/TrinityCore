#!/usr/bin/env python3
"""Compares the creature max health the slice logged (entities.unit.health) with the retail health.

usage: compare.py <Server.log> <targets.tsv> <retail-health.tsv> <out match-table.tsv>
A spawn line gives the health at the instance's player count then; a rescale line the health after a player
entered or left. Normal and Heroic are compared with target(10) x (1 + 0.105 x (n - 10)) at every n read,
Raid Finder and Mythic with the fixed-size target. The table also carries the Warcraft Logs reading at the
same size where one exists.
"""
import csv
import re
import sys
from collections import defaultdict

log, targets_path, retail_path, out_path = sys.argv[1:5]
NAMES = {14: "Normal", 15: "Heroic", 16: "Mythic", 17: "Raid Finder"}
spawn = re.compile(r"Creature (.+?) entry (\d+) map 3004 instance (\d+) difficulty (\d+) level \d+ content tuning \d+: group-size health players (\d+), max health (\d+)")
rescale = re.compile(r"Creature (.+?) entry (\d+) map 3004 instance (\d+) difficulty (\d+): group-size health for (\d+) players, max health \d+ -> (\d+)")

ours = defaultdict(set)   # (diff, entry, n) -> health values
names = {}
for line in open(log, errors="replace"):
    m = spawn.search(line) or rescale.search(line)
    if not m:
        continue
    name, e, _, d, n, h = m.groups()
    e, d, n, h = int(e), int(d), int(n), int(h)
    ours[(d, e, n)].add(h)
    names[e] = name

target = {}
for r in csv.DictReader(open(targets_path), delimiter="\t"):
    target[(int(r["difficulty_id"]), int(r["our_entry"]))] = int(r["target"])
wcl = defaultdict(list)
WCL = {1: 17, 3: 14, 4: 15, 5: 16}
retail_of = {268956: 257758, 266403: 259181}
for r in csv.DictReader(open(retail_path), delimiter="\t"):
    wcl[(WCL[int(r["wcl_difficulty"])], int(r["entry"]), int(r["size"]))].append(int(r["max_health"]))

rows = []
for (d, e, n), hs in sorted(ours.items()):
    if (d, e) not in target:
        continue
    flex = d in (14, 15) and n > 0
    retail = target[(d, e)] * (1 + 0.105 * (n - 10)) if flex else target[(d, e)]
    size = n if flex else ("20" if d == 16 else "25")
    reading = wcl.get((d, retail_of.get(e, e), n if flex else (20 if d == 16 else 25)), [])
    for h in sorted(hs):
        rows.append((e, names[e], d, size, round(retail), h, 100.0 * (h - retail) / retail, "/".join(map(str, sorted(set(reading)))) or "-"))

with open(out_path, "w") as f:
    f.write("entry\tname\tdifficulty\tsize\tretail\tours\tdiff_pct\twcl_reading_at_size\n")
    for r in rows:
        f.write(f"{r[0]}\t{r[1]}\t{r[2]}\t{r[3]}\t{r[4]}\t{r[5]}\t{r[6]:+.4f}\t{r[7]}\n")

print("difficulty  creatures read  with target  readings  within 1%  worst")
for d in (17, 14, 15, 16):
    sub = [r for r in rows if r[2] == d]
    entries_read = {e for (dd, e, _) in ours if dd == d}
    with_target = {r[0] for r in sub}
    worst = max(sub, key=lambda r: abs(r[6]))
    print(f"{NAMES[d]:<11} {len(entries_read):>14} {len(with_target):>12} {len(sub):>9} {sum(abs(r[6]) <= 1 for r in sub):>10}  "
          f"{worst[1]} {worst[0]} n={worst[3]} {worst[6]:+.4f}%")
missing = sorted({(d, e) for (d, e) in target} - {(r[2], r[0]) for r in rows})
print("targets not spawned in the instance (summoned adds):", len(missing))
for d, e in missing:
    print(f"  {NAMES[d]} {e}")

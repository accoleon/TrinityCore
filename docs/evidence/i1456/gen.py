#!/usr/bin/env python3
"""Usage: gen.py slice.tsv lw.tsv  (slice: entry npcflag maps; lw: entry npcflag). Prints stats and SQL."""
import sys
DF = {2444, 2454, 2548, 2516, 2200, 2133, 2022, 2023, 2024, 2025, 2112, 2569}
def rows(p):
    for l in open(p):
        f = l.rstrip("\n").split("\t")
        if f[0].isdigit(): yield f
lw = {int(f[0]): int(f[1]) for f in rows(sys.argv[2])}
out = []
for f in rows(sys.argv[1]):
    e, fl = int(f[0]), int(f[1])
    maps = {int(m) for m in (f[2].split(",") if len(f) > 2 and f[2] not in ("NULL", "") else [])}
    if not fl & 2 and lw.get(e, 0) & 2:
        out.append((e, bool(maps & DF), maps))
sys.stderr.write(f"total={len(out)} dragonflight={sum(o[1] for o in out)}\n")
ids = sorted(o[0] for o in out)
print("-- Quest starters and enders get the quest giver flag LoreWalker gives them.")
print("UPDATE `creature_template` SET `npcflag` = `npcflag` | 2 WHERE `entry` IN (")
print(",\n".join(",".join(map(str, ids[i:i+12])) for i in range(0, len(ids), 12)))
print(");")

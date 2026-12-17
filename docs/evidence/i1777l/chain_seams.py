#!/usr/bin/env python3
"""Split each reference pull's spawns (chain_from_packs.py --sql rows) at its natural seams: single-link clusters of
spawns no farther than LINK yd apart (world `creature` positions); each cluster of 2+ spawns is one chained pull
(chain id = reference pull x 10 + cluster rank). Prints the table and the bot_dungeon_pull_chain VALUES.

Usage: chain_seams.py <rows.txt> <positions.txt (guid id x y z)> [--link YD] [--link-pull PULL:YD ...]"""
import math, sys
link = float(sys.argv[sys.argv.index("--link") + 1]) if "--link" in sys.argv else 40.0
per = {int(a.split(":")[0]): float(a.split(":")[1]) for i, a in enumerate(sys.argv) if i and sys.argv[i - 1] == "--link-pull"}
pos = {}
for l in open(sys.argv[2]):
    a = l.split()
    if a and a[0].isdigit():
        pos[int(a[0])] = (int(a[1]), float(a[2]), float(a[3]), float(a[4]))
ch = {}
for l in open(sys.argv[1]):
    a = [x.strip("(), \n") for x in l.split(",")]
    ch.setdefault(int(a[1]), []).append(int(a[3]))
values = []
assigned = set()   # a spawn two reference pulls claim stays in the first (bot_dungeon_pull_chain: one chain per spawn)
for pull, sp in sorted(ch.items()):
    sp = [s for s in sp if s not in assigned]
    assigned.update(sp)
    yd = per.get(pull, link)
    cl = [[s] for s in sp]
    merged = True
    while merged:
        merged = False
        for i in range(len(cl)):
            for j in range(i + 1, len(cl)):
                if min(math.dist(pos[a][1:3], pos[b][1:3]) for a in cl[i] for b in cl[j]) <= yd:
                    cl[i] += cl[j]; del cl[j]; merged = True; break
            if merged:
                break
    for rank, k in enumerate(sorted((c for c in cl if len(c) >= 2), key=lambda c: (-len(c), min(c))), 1):
        span = max(math.dist(pos[a][1:3], pos[b][1:3]) for a in k for b in k)
        cx = sum(pos[a][1] for a in k) / len(k); cy = sum(pos[a][2] for a in k) / len(k)
        cid = pull * 10 + rank
        print(f"reference pull {pull:2d} chain {cid:3d}: {len(k):2d} spawns, centre ({cx:.0f}, {cy:.0f}), span {span:.0f} yd, link {yd:.0f} yd")
        for i, s in enumerate(sorted(k)):
            values.append(f"(2825, {cid}, {i}, {s}, {pos[s][0]})")
    for k in cl:
        if len(k) < 2:
            print(f"reference pull {pull:2d} left alone: spawn {k[0]} ({pos[k[0]][1]:.0f}, {pos[k[0]][2]:.0f})")
print("VALUES")
print(",\n".join(values) + ";")

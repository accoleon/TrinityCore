#!/usr/bin/env python3
"""Usage: gen.py lw.tsv ours.tsv spawns.tsv [--sql]
Inputs are `entry KillCredit1 KillCredit2` (LoreWalker, ours: all rows) and `id map count` (spawns)."""
import sys, collections
rd = lambda p: [l.rstrip("\n").split("\t") for l in open(p) if l.strip()]
lw = {int(r[0]): (int(r[1]), int(r[2])) for r in rd(sys.argv[1])}
ours = {int(r[0]): (int(r[1]), int(r[2])) for r in rd(sys.argv[2])}
sp = collections.defaultdict(dict)
for i, m, c in rd(sys.argv[3]): sp[int(i)][int(m)] = int(c)
fill = {1: collections.defaultdict(list), 2: collections.defaultdict(list)}
diff = []
for e, (a, b) in sorted(lw.items()):
    if e not in ours: continue
    for k, (o, l) in enumerate(zip(ours[e], (a, b)), 1):
        if l and o == 0 and l in ours: fill[k][l].append(e)
        elif l and o and o != l: diff.append((e, k, o, l))
DI = {2444, 2454, 2548, 2516, 2574}
if "--sql" in sys.argv:
    print("-- Fill KillCredit1/KillCredit2 from the reference data where ours is 0 and the credit creature exists.")
    for k in (1, 2):
        for v, es in sorted(fill[k].items()):
            print(f"UPDATE `creature_template` SET `KillCredit{k}` = {v} WHERE `KillCredit{k}` = 0 AND `entry` IN ({','.join(map(str, es))});")
else:
    for k in (1, 2):
        es = [e for v in fill[k].values() for e in v]
        print(f"KillCredit{k} fills: {len(es)} entries, {sum(1 for e in es if sp[e])} with spawns, {sum(1 for e in es if any(m in DI for m in sp[e]))} on Dragon Isles maps {sorted(DI)}")
    print("differing nonzero:", len(diff))
    for d in diff: print("  entry %d KillCredit%d ours %d lw %d" % d)

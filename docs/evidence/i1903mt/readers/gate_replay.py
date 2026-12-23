"""gate_replay.py PICKLES TREE: the gate's picks of the puller, and those that left the spawn of the pick before for another within 20 s with no use of any spawn between."""
import sys, collections as C
sys.path.insert(0, sys.argv[2] + "/docs/evidence/i1903mj/readers")
import mj
for P in mj.load(sys.argv[1]):
    last = None; n = turns = same = 0; pairs = C.Counter()
    for e in P["ev"]:
        d = e[4]
        if e[2] != "gate": continue
        if e[3] == "use" and d.get("result") == "used": last = None
        if e[3] == "pick":
            n += 1
            if last and e[0] - last[0] < 20:
                if last[1] != d["spawn"]: turns += 1; pairs[tuple(sorted((last[1], d["spawn"])))] += 1
                else: same += 1
            last = (e[0], d["spawn"])
    print(P["s"], P["lv"], "picks", n, "turned to another spawn without a use", turns, "same again", same, pairs.most_common(2))

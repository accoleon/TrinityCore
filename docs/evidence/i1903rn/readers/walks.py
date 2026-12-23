"""walks.py READERS PICKLEDIR REF.json KEY...: the stretches of a key without a blow either way (4 s and longer), the tank's place at both ends, how long it walked and
stood in them, what its rows name as the reason, and what the log's tank did between the same two places (seconds, share of them in a fight).
READERS: docs/evidence/i1903rg/readers; PICKLEDIR: one pickle per key of its mj.py."""
import sys, json, math, pickle, bisect, collections as C
sys.path.insert(0, sys.argv[1])
import mj, ref, re
W = {}
for l in open('/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide'):
    if m := re.match(r"route keystone/blood (\d+) spawn ([\d,]+)", l):
        for s in m[2].split(','): W[int(s)] = int(m[1])
ref.way = lambda *a: W
import keys
RF = json.load(open(sys.argv[3])); T = RF["tank"]
rf = keys.spans([x[0] for x in RF["done"]] + [x[0] for x in RF["taken"] if x[2]])
fights = lambda t: any(a <= t <= b for a, b in rf)
def near(p, after):
    return min((math.dist(p, (x, y)), t) for t, x, y in T if t >= after)
def log(a, b):
    """the log's tank from the place a to the place b, looked for near both"""
    da, ta = near(a, 0); c = [(math.dist(b, (x, y)), t) for t, x, y in T if ta <= t <= ta + 200]; db, tb = min(c, default=(999, ta))
    n = int(tb - ta); f = sum(fights(ta + i) for i in range(n))
    return f"log {ta:.0f}-{tb:.0f} ({n} s, {f} in a fight; {da:.0f} and {db:.0f} yd off)"
tot = {}
for k in sys.argv[4:]:
    P = pickle.load(open(f"{sys.argv[2]}/{k}.pkl", "rb")); o = keys.build(P); cl = o["cls"]; tk = next(g for g in P["mem"] if mj.role(P["mem"][g]) == "tank")
    pos = [(e[0], e[5], e[6]) for e in P["ev"] if e[1] == tk and e[5] is not None]; ts = [p[0] for p in pos]
    at = lambda t: pos[max(0, min(len(pos) - 1, bisect.bisect_left(ts, t)))][1:]
    print(f"== {k}: {C.Counter(cl)}"); i = 0; rows = []
    while i < len(cl):
        if cl[i] == "fight": i += 1; continue
        j = i
        while j < len(cl) and cl[j] != "fight": j += 1
        if j - i >= 4:
            a, b = at(i), at(j); c = C.Counter(cl[i:j]); why = C.Counter()
            for e in P["ev"]:
                if e[0] < i - 1: continue
                if e[0] > j + 1: break
                d = e[4]; w = d.get("why") or d.get("reason") or d.get("result") or d.get("what")
                if e[1] == tk and w and (e[2] in ("pull", "gate", "passage", "boon", "navlink", "carry", "shelter", "lead", "travel", "mount", "step", "run")) and e[3] not in ("stand_pack", "engaged", "kill", "target", "arrive", "phase"): why[f"{e[2]}.{e[3]}:{w}"] += 1
            nxt = next((e[4].get("name") for e in P["ev"] if e[0] >= j - 2 and e[2] == "pull" and e[3] == "engaged"), None)
            path = [p for p in pos if i <= p[0] <= j]; yd = sum(math.dist(path[x][1:], path[x + 1][1:]) for x in range(len(path) - 1))
            rows.append((j - i, f"{i}-{j} {j - i} s (walk {c['walk']}, stand {c['wait']}, recover {c['recover']}) {yd:.0f} yd ({a[0]:.0f},{a[1]:.0f})->({b[0]:.0f},{b[1]:.0f}) next {nxt} | {log(a, b)} | " + ", ".join(f"{x} {n}" for x, n in why.most_common(7))))
        i = j
    for n, r in rows: print("  ", r)

"""drift.py: does the learning drift? One creature-second's damage by the size of the fight it was seen in, the learned rows over the fights, and each party's model from its first to its last decision."""
import json, sqlite3
from lib import *
RUNS = {"hc": (3, 4, 5), "hl": (3, 4, 5, 6, 7), "hn": (3, 5), "hr12": (6, 7), "hr3": (9,), "hs": (3, 4), "p3": (2,), "p4": (3,)}; I = []; M = collections.defaultdict(list); RW = collections.defaultdict(list)
for k, rs in RUNS.items():
    c = sqlite3.connect(f"file:{TMP}/{k}.sqlite?mode=ro", uri=True)
    for r in rs:
        hold = collections.defaultdict(list)
        for p, in c.execute("select payload from event where run_id=? and subsystem='Group' and feature='pull' and type='capacity' order by id", (r,)):
            p = json.loads(p); g = p["group"]
            if p["result"] == "incoming": hold[g].append(p); RW[k, r, p["entry"], p["key_level"]].append(p)
            elif p["result"] == "learn": I += [(k, r, p["creatures_mean"], p["member_died"], p["seconds"], x) for x in hold.pop(g, [])]
            elif p["result"] == "decide": M[k, r, g].append(p)
print("1. damage a creature-second (k, scaled to +24) by the fight's mean creatures: total damage over total creature-seconds [creature-seconds]")
for e in (241813, 241816, 245855, 241808, 241809, 241814, 241872, 241874, 241911, 241876, 241869):
    for nm in ("tank_dps", "other_dps"):
        o = []
        for lo, hi in ((0, 3), (3, 5), (5, 7), (7, 30)):
            v = [(x[nm] / mult(x["key_level"]) * mult(24), x["creature_s"]) for k, r, n, d, s, x in I if x["entry"] == e and lo <= n < hi]; w = sum(b for a, b in v); o.append(f"{sum(a * b for a, b in v) / w / 1e3:6.0f} [{w:5.0f}]" if w else "     -        ")
        print(f"   {e} {nm:9s} seed {SEED[e][0 if nm[0] == 't' else 1] / 1e3:4.0f} | <3 {o[0]} | 3-5 {o[1]} | 5-7 {o[2]} | 7+ {o[3]}")
print("2. the rows of party run 3 and 4 over their fights (from the seeds): the value after fight 1, 3, 10, 30, last, over the seed")
for key in sorted(RW, key=str):
    if key[0] in ("p3", "p4") and len(RW[key]) >= 12 and key[2] in SEED:
        v = RW[key]; sc = mult(key[3]) / mult(24); s = SEED[key[2]]; ix = [i for i in (0, 2, 9, 29, len(v) - 1) if i < len(v)]; f = lambda n, b: " ".join(f"{v[i][n] / sc / b:.2f}" for i in ix) if b > 0 else "-"
        print(f"   {key[0]} {key[2]} +{key[3]} {len(v):3d} fights | tank {f('row_tank_dps', s[0])} | others {f('row_other_dps', s[1])} | drop {f('row_other_drop', s[4])}")
print("3. each party's model by its decision number, 10/50/90 %")
for lo, hi in ((1, 1), (2, 3), (4, 6), (7, 12), (13, 99)):
    P = [d for v in M.values() for i, d in enumerate(v, 1) if lo <= i <= hi]; print(f"   decision {lo}-{hi} ({len(P)}):", " | ".join(f"{n} " + "/".join(f"{x:.3g}" for x in q([d[n] for d in P], .1, .5, .9)) for n in ("tank_reach", "other_reach", "party_heal", "tank_own", "other_own", "d1", "aoe_exp", "scale")))

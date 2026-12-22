"""compare.py: the casts of the Tenders in every recorded gather of five archives (../i1903fi/extract.py, ../i1903fn/casts.py) against the projection's of the same gather, by the most
Tenders alive together: begun, finished, their damage a second and the health given back. The projection runs the fight at the margin 1 (`Simulate`)."""
import collections, pickle, statistics as st
import castlib as C, replay as R
from castlib import P
casts, _ = pickle.load(open("/tmp/fn/ours.pkl", "rb")); by = collections.defaultdict(list)
for o in casts:
    if o["entry"] == C.TENDER: by[o["set"], o["run"], frozenset(o["m"])].append(o)
C.setup(24); T = collections.defaultdict(lambda: collections.Counter())
for f, (tg, body, draw, d1, a, lust) in R.CASES:
    k = by.get((f["key"][0], f["key"][1], frozenset(f["role"])))
    if not k: continue
    s = f["o"]["fight_s"]; x = [o for o in k if f["tkey"] - 1 <= o["since"] <= f["tkey"] + s]
    if not any(e == C.TENDER for _, e, _ in tg): continue
    tl = [z for z in f["life"].values() if z[2] == C.TENDER]; n = max(sum(z[0] <= t <= z[1] for z in tl) for t in [z[0] for z in tl])
    r = P.project("cast", tg, body("new"), draw, d1, a, lust, 1.0, .67, 245e3); c = C.counts("cast"); fin = [o for o in x if o["how"] == "completed"]
    for g in (f"{n} together", "7+ creatures" if len(tg) >= 7 else "1-6 creatures", "all"):
        q = T[g]; q["n"] += 1; q["s"] += s; q["ps"] += min(c["kill"], 300) ; q["begun"] += len(x); q["fin"] += len(fin); q["dmg"] += sum(o["dmg"] for o in fin); q["heal"] += sum(o["healed"] for o in fin)
        q["pb"] += c["begun"]; q["pf"] += c["finished"]; q["ph"] += c["healed"]
print("per gather: fight s, begun, finished (a minute of the fight), health given back; recorded | projected")
for g, q in sorted(T.items()):
    n = q["n"]; print(f"{g:14s} {n:4d} gathers  {q['s'] / n:4.0f} s  begun {q['begun'] / n:5.1f}  finished {q['fin'] / n:4.2f} ({60 * q['fin'] / q['s']:.2f})  damage {q['dmg'] / q['s'] / 1e3:4.1f}k/s  healed {q['heal'] / n / 1e6:5.1f}M"
          f"  |  {q['ps'] / n:4.0f} s  begun {q['pb'] / n:5.1f}  finished {q['pf'] / n:4.2f} ({60 * q['pf'] / q['ps']:.2f})  healed {q['ph'] / n / 1e6:5.1f}M")

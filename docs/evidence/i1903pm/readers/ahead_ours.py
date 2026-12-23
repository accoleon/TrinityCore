"""Heals with a cast time, ours: Holy Light 82326 by the health at the decision, the strike known then to land within the bar, the loss that
came before it landed, overheal; and what the rule of the slice says of each decision."""
from lib import *
import re
BAR = 1300
tot = collections.Counter(); rows = []
for P in parties():
    h = our_healer(P); byname = {m["name"]: g for g, m in P.members.items()}
    D = kinds(P, h, "heal", "cast", P.start, P.last); L = kinds(P, h, "heal", "done", P.start, P.last)
    T = {g: kinds(P, g, "damage", "taken", P.start, P.last) for g in P.members}
    for t, _, d in D:
        if d["spell"] != 82326 or d["target"] not in byname: continue
        done = next(((u, x) for u, _, x in L if x["spell"] == 82326 and x["target"] == d["target"] and t < u < t + 2600), None)
        if not done: tot["no landing within 2.6 s"] += 1; continue
        u, x = done; g = byname[d["target"]]
        lost = sum(100 * y["health_removed"] / y["max_hp"] for v, _, y in T[g] if t < v <= u)
        strike = 0
        for m in re.finditer(r"([\d.]+)% spell (\d+) from '[^']*'(?: \([^)]*\))? in ([\d.]+) s(?:, hit in ([\d.]+) s)?", d.get("incoming") or ""):
            if float(m[4] or m[3]) * 1000 <= BAR: strike += float(m[1])
        rows.append((d["now_pct"], strike, lost, 100 * x["overheal"] / max(1, x["amount"]), (u - t) / 1e3, d["projected_pct"], P.level, d.get("incoming")))
v = rows; q = lambda k, vv: [round(z) for z in st.quantiles([y[k] for y in vv], n=4)]
print("Holy Light with a landing", len(v), dict(tot), "bar", round(st.median(x[4] for x in v), 2), "health at the begin", q(0, v), "overheal", round(st.mean(x[3] for x in v)))
f = [x for x in v if x[0] >= 90]; print("begun at 90 % or more", len(f), "overheal", round(st.mean(x[3] for x in f)), "lost 15 % before the landing", sum(x[2] >= 15 for x in f))
full = [x for x in v if x[0] >= 98]; s = [x for x in full if x[0] - x[1] <= 90]
print("begun at 98 % or more", len(full), "| a known strike of 10 % or more lands within the bar:", len(s), "overheal", round(st.mean(x[3] for x in s)) if s else "-", "| no such strike:", len(full) - len(s), "overheal", round(st.mean(x[3] for x in full if x not in s)))
for x in s[:25]: print("   ", [round(y, 1) for y in x[:6]], x[6], x[7][:160])

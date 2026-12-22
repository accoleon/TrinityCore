#!/usr/bin/env python3
"""ref_pulls.py WORKDIR SPAWNS.tsv GUIDE: the whole run of nMqTCFLx9XH31vG6#14 on our spawns, one row a creature and one a pull. Seconds are the fight's; the
key starts at 7.1. A pull is a pack of the guide's blood route; it overlaps when an earlier pull still has a living creature at its first hit. The stand is the
median place of the Death Knight from the pull's last first hit to the next pull's first hit (or its own last death)."""
import sys, json, re, statistics as st
W, SP, G = sys.argv[1:4]
sys.argv = ["match.py", W + "/units.json", SP, G]
from match import U, S, pair, W as F, units
P = json.load(open(W + "/players.json"))["DeathKnight"]
a, _ = pair(units); route = {}; boss = {}
for l in open(G):
    if m := re.match(r"route keystone/blood (\d+) spawn ([\d,]+)( into \d+)?", l):
        for sp in m[2].split(","): route[sp] = int(m[1])
        boss[int(m[1])] = bool(m[3])
rows = []; unmatched = []
for i, u in enumerate(units):
    sp = S[a[i][0]]["guid"] if i in a else None
    if sp == "11000603": sp = "11000594"                                    # the walking Gatherer (world migration)
    if sp is None and u["key"] == "318.10": sp = "11000557"                 # 62 yd: the third creature of the Matriarch's formation, met at the boss
    if sp is None: unmatched.append(u)
    rows.append((u, sp, route.get(sp)))
print("## Creatures\n\nfirst hit | death | creature | first place in the log | our spawn, its place, yards | pull | forces")
for u, sp, r in rows:
    s = next((x for x in S if x["guid"] == sp), None); p = u["pos"][0]
    d = ((float(s["x"]) - p[1]) ** 2 + (float(s["y"]) - p[2]) ** 2) ** .5 if s else 0
    print(f'{u["first"]:.1f} | {u["death"]:.1f} | {u["name"]} | ({p[1]:.0f}, {p[2]:.0f}) | ' + (f'{sp} ({float(s["x"]):.0f}, {float(s["y"]):.0f}) {d:.0f}' if s else "none") + f' | {r or "-"} | {F.get(u["entry"], 0)}')
print("\nnot matched:", "; ".join(f'{u["name"]} first hit {u["first"]:.1f} s at ({u["pos"][0][1]:.0f}, {u["pos"][0][2]:.0f}), dead {u["death"]:.1f} s, 0 forces' for u in unmatched) or "none")
pulls = {}
for u, sp, r in rows:
    if r: pulls.setdefault(r, []).append(u)
B = [(245.5, 499.4, "The Hoardmonger"), (984.7, 1240.8, "Sentinel of Winter"), (1587.2, 1829.1, "Nalorakk")]
print("\n## Pulls\n\npull | first hits | last death | creatures | overlaps | tank stands at | forces of the pull | forces killed by its last death")
order = sorted(pulls, key=lambda r: min(u["first"] for u in pulls[r])); dead = sorted((u["death"], F.get(u["entry"], 0)) for u, _, _ in rows if u["death"])
for k, r in enumerate(order):
    us = pulls[r]; f0, f1, d1 = min(u["first"] for u in us), max(u["first"] for u in us), max(u["death"] for u in us)
    over = [str(q) for q in order[:k] if max(u["death"] for u in pulls[q]) > f0] + [n for b0, b1, n in B if b0 < f0 < b1]
    nxt = min([min(u["first"] for u in pulls[q]) for q in order[k + 1:k + 2]] + [d1] + [b0 for b0, _, _ in B if b0 > f1])
    v = [p for p in P if f1 <= p[0] <= max(nxt, f1 + 3)]
    into = [n for b0, b1, n in B if f0 < b0 < d1]
    c = {}
    for u in us: c[u["name"]] = c.get(u["name"], 0) + 1
    print(f'{r} | {f0:.0f}-{f1:.0f} | {d1:.0f} | ' + ", ".join(f"{n} x{x}" for n, x in c.items()) + f' | {", ".join(over) or "-"}{" ; carried into " + into[0] if into else ""} | '
          + (f'({st.median(p[1] for p in v):.0f}, {st.median(p[2] for p in v):.0f})' if v else "-") + f' | {sum(F.get(u["entry"], 0) for u in us)} | {sum(x for t, x in dead if t <= d1)}')

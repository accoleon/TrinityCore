"""counts.py DB RUN [ALL]: per first pull of Nalorakk (ALL: every pull of 40 s or more): result, seconds, his health left, deaths, Onslaught hits outside the barrier, members hit twice by one
Echoing Maul, Forceful Slam on others than the tank, Echoing Fury and Spectral Slash hits; medians by keystone level (a suffix k? is +24)."""
import sys, os, sqlite3, collections as C
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ours import load, role
db, run = sys.argv[1], int(sys.argv[2]); every = len(sys.argv) > 3
left = {e: (h, m) for e, h, m in sqlite3.connect(f"file:{db}?mode=ro", uri=True).execute("select encounter,health_end,max_health from encounter_target where entry=246404")}
seen = set(); S = C.defaultdict(list)
for p in load(db, run, "Nalorakk", ("Combat.damage",)):
    if (p["tag"] in seen and not every) or p["len"] < 40 and every: continue
    seen.add(p["tag"]); n = C.Counter(); m = C.defaultdict(list); d8 = [(round(d[1]), role(p, d[0]), d[2]) for d in p["deaths"]]
    for t, g, k, ty, x, y, d in p["ev"]:
        if ty != "taken": continue
        s = d.get("spell"); tank = role(p, g) == "Brew"
        if s == 1297793 and d["original"] >= 4e5 * (1 if p["tag"][0] not in "jk" else 1.6): n["outside"] += 1; n["outside others"] += not tank
        if s == 1242887: m[g, round(t / 2)].append(t)
        if s == 1297797 and not tank: n["slam others"] += 1
        if s == 1243408: n["fury tank" if tank else "fury others"] += 1
        if s == 1255577: n["slash"] += 1
        if s == 1262253: n["scream"] += 1
    n["maul twice"] = sum(len(v) > 1 for v in m.values()); n["maul"] = len(m)
    h, mx = left.get(p["id"], (0, 1)); lv = 24 if p["tag"][0] in "jk" else 20
    S[lv].append((p["result"], p["len"], 100 * h / mx, len(d8)))
    print(f"{p['tag']} +{lv} {p['result']} {p['len']:.0f} s, health left {100*h/mx:.0f}% | deaths {d8} | " + ", ".join(f"{k} {v}" for k, v in sorted(n.items()) if v))
for lv, v in sorted(S.items()): print(f"+{lv}: {sum(r[0] == 'kill' for r in v)} kills in {len(v)} pulls; kill seconds {sorted(round(r[1]) for r in v if r[0] == 'kill')}; deaths {sum(r[3] for r in v)}")

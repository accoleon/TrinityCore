"""Glacial Torment 1235549 on each target: seconds held and what ended it, references beside ours.
usage: torment.py REF_POS_DIR DB RUN ID,ID..."""
import sys, os, collections as C
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903dv"))
from ref_geometry import Run
from ours import load, role
A = 1235549
for lvl in (19, 20, 21, 22, 23, 24, 25):
    r = Run(f"{sys.argv[1]}/pos_{lvl}.json"); up = {}; rows = C.defaultdict(list)
    dis = [(r.t(e), r.n(e["sourceID"]), e["targetID"], e.get("abilityGameID")) for e in r.ev if e["dt"] == "DispelsF" and e.get("extraAbilityGameID") == A]
    casts = [(r.t(e), e["sourceID"], e["abilityGameID"]) for e in r.ev if e["dt"] == "CastsF" and e["type"] == "cast"]
    for e in r.ev:
        if e["dt"] != "DebuffsF" or e.get("abilityGameID") != A: continue
        k = e["targetID"]
        if e["type"] == "applydebuff": up[k] = r.t(e)
        elif e["type"] == "removedebuff" and k in up:
            s = up.pop(k); t = r.t(e); d = next((f"dispel {x[1]} {x[3]}" for x in dis if x[2] == k and abs(x[0] - t) < .3), None)
            own = [x[2] for x in casts if x[1] == k and -.3 <= t - x[0] < .3]
            tick = sum(1 for x in r.ev if x["dt"] == "DamageTakenF" and x.get("abilityGameID") == A and x["type"] == "damage" and x.get("targetID") == k and s - .1 <= r.t(x) <= t + .1)
            rows[round(s)].append(f"{r.n(k)[:7]} {t-s:.1f}s {tick} ticks {d or ('own ' + str(own) if t - s < 15.5 else 'ran out')}")
    print(f"+{lvl} {r.len:.0f} s"); [print("   ", s, " | ".join(v)) for s, v in sorted(rows.items())]
for p in load(sys.argv[2], int(sys.argv[3]), "Sentinel of Winter", ("Combat.dispel",), [int(x) for x in sys.argv[4].split(",")]):
    app = {}; print(f"{p['tag']} {p['result']} {p['len']:.0f} s")
    rows = C.defaultdict(list)
    for t, g, f, ty, x, y, d in p["ev"]:
        if ty == "applied" and d.get("aura") == A: app[d["app"]] = (t, d["target"][:4])
        if ty == "ended" and d.get("aura") == A and d["app"] in app:
            s, n = app[d["app"]]; rows[round(s)].append(f"{n} {t-s:.1f}s {d.get('how') or d.get('why') or d.get('by') or d.get('mode')}")
    [print("   ", s, " | ".join(v)) for s, v in sorted(rows.items())]

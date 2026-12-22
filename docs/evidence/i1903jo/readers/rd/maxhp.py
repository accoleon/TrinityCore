"""maxhp.py REF WAVE...: the lowest and highest maximum health (thousands) of every member per 5 s, from its damage rows; the reference from its resource rows."""
from common import *
from lib import ref
import os
r = ref("26582959"); pl = r.players(); T0 = 31.0
who = {a: ("tank" if v["role"] == "tank" else "healer" if v["role"] == "healer" else v["spec"].split("-")[1]) for a, v in pl.items()}
M = C.defaultdict(list)
for dt in ("DamageTaken", "Healing", "Casts"):
    for e in r.events(dt, "Friendlies", check=False):
        a = e.get("sourceID") if e.get("resourceActor") == 1 else e.get("targetID")
        if e.get("maxHitPoints") and a in who: M[who[a]].append((r.fs(e["timestamp"]) - T0, e["maxHitPoints"]))
Q = [("ref", M)]
for f in sys.argv[2:]:
    for s, P in pickle.load(open(f, "rb")).items():
        D = C.defaultdict(list)
        for x in P["taken"]:
            if x[8]: D[x[1]].append((x[0], x[8]))
        Q.append((s, D))
for n, D in Q:
    print(f"== {n}   " + " ".join(f"{t:>9}" for t in range(-10, 70, 5)))
    for m in ORDER:
        o = []
        for t in range(-10, 70, 5):
            v = [h for s, h in D[m] if t <= s < t + 5]; o.append(f"{min(v)/1e3:4.0f}-{max(v)/1e3:4.0f}" if v else "    -    ")
        print(f"{m:7}" + " ".join(o))

"""refpos.py: the reference members' yards from the tank, second by second round its first stand (fight second 31)."""
from common import *
from lib import ref
r = ref("26582959"); pl = r.players(); T0 = 31.0
who = {a: ("tank" if v["role"] == "tank" else "healer" if v["role"] == "healer" else v["spec"].split("-")[1]) for a, v in pl.items()}
pos = C.defaultdict(list)
for dt, tt in (("Casts", "Friendlies"), ("DamageTaken", "Friendlies"), ("DamageTaken", "Enemies"), ("Healing", "Friendlies"), ("Resources", "Friendlies")):
    try: evs = r.events(dt, tt, check=False)
    except Exception: continue
    for e in evs:
        if e.get("x") is None: continue
        a = e.get("sourceID") if e.get("resourceActor") == 1 else e.get("targetID")
        if a in who: pos[who[a]].append((r.fs(e["timestamp"]) - T0, e["x"] / 100, e["y"] / 100))
import math
for m in ORDER: pos[m].sort()
def at(m, t):
    p = min(pos[m], key=lambda p: abs(p[0] - t)); return p if abs(p[0] - t) < 1.6 else None
S = at("tank", 0)
for m in ORDER:
    out = []
    for t in range(-24, 13, 2):
        p, q = at(m, t), at("tank", t)
        out.append(f"{t}:" + ("-" if not p or not q else f"{math.dist(p[1:], (S if m == 'tank' else q)[1:]):.0f}"))
    print(f"{m:7}", " ".join(out))

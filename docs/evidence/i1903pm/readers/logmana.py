"""The logged healers' mana: at each boss's first strike, its lowest, its end; spent and returned per second; and at each trash pull's start."""
from lib import *
import json
for run in RUNS:
    r = ref(run); h = healer(r); S = {}
    for dt in ("Casts", "Healing", "DamageDone", "DamageTaken"):
        for e in r.events(dt, check=False):
            who = e.get("sourceID") if e.get("resourceActor") == 1 else e.get("targetID") if e.get("resourceActor") == 2 else None
            if who != h: continue
            for c in e.get("classResources") or []:
                if c.get("type") == 0 and c.get("max", 0) > 1000: S[r.fs(e["timestamp"])] = 100 * c["amount"] / c["max"]
    T = sorted(S); print(run, "mana samples", len(T))
    at = lambda t: S[min(T, key=lambda x: abs(x - t))]
    for name, a, b in ((p.get("name"), p.get("start_s") or p.get("start"), p.get("end_s") or p.get("end")) for p in r.record.get("pulls", []) if p.get("boss", True)): pass
    B = {"26968381": ((244.4, 498.3), (983.6, 1239.8), (1586.2, 1829.1)), "22980036": ((244.8, 450.9), (853.4, 1039.9), (1298.1, 1479.5))}[run]
    for (a, b), n in zip(B, ("Hoardmonger", "Sentinel", "Nalorakk")):
        w = [S[t] for t in T if a <= t <= b]; up = sum(max(0, y - x) for x, y in zip(w, w[1:])); dn = sum(max(0, x - y) for x, y in zip(w, w[1:]))
        print(f"  {n:12} opens {at(a):.0f}  lowest {min(w):.0f}  ends {at(b):.0f}  spent {dn/(b-a):.2f} %/s  returned {up/(b-a):.2f} %/s  net {(at(a)-at(b))/(b-a):+.3f} %/s")
    print("  mana each 60 s:", [round(at(t)) for t in range(0, int(T[-1]), 60)])

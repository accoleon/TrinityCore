"""Every charge block event and Echoing Fury of one party, seconds from the pull, positions relative to Zul'jarra. usage: trace.py DB RUN TAG [FROM TO]"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903kq/readers"))
from ours import load, ROLE
ROLE.update({268: "Brew", 250: "Blood", 65: "Holy", 71: "Arms", 262: "Ele", 261: "Sub"})
ZX, ZY = 4957.34, -4844.57
a, b = (float(v) for v in sys.argv[4:6]) if len(sys.argv) > 5 else (0, 9e9)
for p in load(sys.argv[1], int(sys.argv[2]), "Nalorakk", ("Combat.avoid", "Combat.damage", "Combat.death", "Combat.knockback")):
    if p["tag"] != sys.argv[3]: continue
    for t, g, k, ty, x, y, d in p["ev"]:
        if not a <= t <= b: continue
        r = ROLE.get(p["who"][g][2])
        at = f"{t:7.2f} {r:6} ({(x or 0)-ZX:5.1f},{(y or 0)-ZY:5.1f})"
        if k == "Combat.avoid" and str(d.get("what", "")).startswith("block"):
            print(at, d["what"], {q: (round(v, 1) if isinstance(v, float) else v) for q, v in d.items() if q not in ("what", "entry", "target_entry", "aura_id", "spot_x", "spot_y", "listed", "moving")}, "spot (%.1f,%.1f)" % (d["spot_x"] - ZX, d["spot_y"] - ZY) if "spot_x" in d else "")
        elif k == "Combat.damage" and ty == "taken" and d.get("spell") in (1243408, 1262253): print(at, "HIT" if d["spell"] == 1243408 else "SCREAM", d["damage"], f"hp {d['hp']}/{d['max_hp']}")
        elif k == "Combat.death" and ty == "died": print(at, "DIED")

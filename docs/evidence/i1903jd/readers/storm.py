"""storm.py DB RUN [ID,ID]: every one-soaker circle of the Sentinel of Winter: when it ends, who had the order, how far outside, its outcome."""
import sys, os, collections as C
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903iy/readers"))
from ours import load, role
ids = [int(x) for x in sys.argv[3].split(",")] if len(sys.argv) > 3 else None
for p in load(sys.argv[1], int(sys.argv[2]), "Sentinel of Winter", ids=ids):
    print(f"== {p['tag']} {p['result']} {p['len']:.0f} s")
    det = sorted({round(e[0], 1) for e in p["ev"] if e[2] == "Combat.damage" and e[3] == "taken" and e[6].get("spell") == 1263597})
    hit = [(round(e[0], 1), role(p, e[1])) for e in p["ev"] if e[2] == "Combat.damage" and e[3] == "taken" and e[6].get("spell") == 1263590]
    out = [(round(e[0], 1), role(p, e[1])) for e in p["ev"] if e[2] == "Combat.damage" and e[3] == "taken" and e[6].get("spell") == 1297749]
    print("  detonations", det, "| circle hits", hit, "| outside", out)
    for t, g, f, ty, x, y, d in p["ev"]:
        if f == "Group.controller" and d.get("kind") == "soak" and d.get("spell") == 1263585 and d.get("state") not in ("accepted",):
            print(f"  {t:6.1f} {role(p, g):6s} {ty} {d.get('state')} {d.get('reason') or d.get('why') or ''} dist {d.get('distance')} land {d.get('land_in_ms')} side {d.get('side')}")

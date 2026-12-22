"""One line a member per 2 s of a pull: position, yards to the core and the boss, damage by target, kinds of movement rows. usage: window.py DB RUN ENCOUNTER FROM TO"""
import sys, os, collections as C, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ours import load, role
a, b = float(sys.argv[4]), float(sys.argv[5])
p = load(sys.argv[1], int(sys.argv[2]), sys.argv[6] if len(sys.argv) > 6 else "Sentinel of Winter", ids=[int(sys.argv[3])])[0]
for g in p["who"]:
    print("==", p["tag"], role(p, g))
    s = a
    while s < b:
        W = [e for e in p["ev"] if e[1] == g and s <= e[0] < s + 2]
        pos = next(((round(x, 1), round(y, 1)) for t, _, k, ty, x, y, d in W if x), None)
        dm = C.Counter(); ow = C.Counter(); tk = []
        for t, _, k, ty, x, y, d in W:
            if k == "Combat.damage" and ty == "done": dm[(d.get("target") or "?")[:10]] += (d.get("amount") or 0) // 1000
            elif k == "Combat.damage" and ty == "taken" and (d.get("damage") or 0) > 1e5: tk.append(f"{d.get('spell_name') or d.get('spell')} {d['damage']//1000}k")
            elif k == "Movement.owner" and ty == "claim": ow["own:" + d.get("owner", "")] += 1
            elif k == "Combat.avoid": ow[d.get("what", "") + ":" + str(d.get("refusal") or d.get("source") or "")] += 1
            elif k == "Combat.spacing": ow[ty[:6] + ":" + str(d.get("what"))] += 1
            elif k == "Combat.encounter": ow["enc:" + ty + ":" + str(d.get("why") or d.get("way") or "") + str(d.get("spell") or "")] += 1
            elif k == "Group.controller" and ty == "order": ow["ord:" + str(d.get("kind")) + ":" + str(d.get("state"))] += 1
        print(f" {s:5.0f} {pos} dmg {dict(dm)} took {tk} | {dict(ow.most_common(7))}")
        s += 2

"""place.py DB RUN [ID,ID]: where the boss stands (last tank_at row before the cores) and where each pair of Shivercores lands, per cycle, with their distance
to the boss and to each other."""
import sys, os, math
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903iy/readers"))
from ours import load
ids = [int(x) for x in sys.argv[3].split(",")] if len(sys.argv) > 3 else None
for p in load(sys.argv[1], int(sys.argv[2]), "Sentinel of Winter", kinds=("Group.pull", "Combat.encounter"), ids=ids):
    out = []
    for c in range(6):
        a = c * 63.1 + 25; b = a + 12
        boss = None; stands = []
        for t, g, f, ty, x, y, d in p["ev"]:
            if f == "Combat.encounter" and ty == "stand" and d.get("kind") == "tank_at" and c * 63.1 + 12 < t < a + 3.5: stands.append((round(t - c * 63.1), round(d["boss_x"]), round(d["boss_y"]), round(d["spot_yd"], 1), round(math.degrees(d["boss_facing"]))))
        cores = []
        for t, g, f, ty, x, y, d in p["ev"]:
            if f == "Group.pull" and ty == "engaged" and d.get("entry") == 244759 and a < t < b and d["guid"] not in [k[0] for k in cores]: cores.append((d["guid"], d["x"], d["y"]))
        if not stands or not cores: continue
        bx, by = stands[-1][1:3]
        s = " ".join(f"({x:.0f},{y:.0f}) {math.hypot(x-bx, y-by):.0f}yd" for _, x, y in cores)
        two = f" apart {math.hypot(cores[0][1]-cores[1][1], cores[0][2]-cores[1][2]):.0f}" if len(cores) > 1 else ""
        out.append(f"   c{c+1} boss {stands[-4:]} cores {s}{two}")
    print(f"== {p['tag']} {p['result']} {p['len']:.0f}"); print("\n".join(out))

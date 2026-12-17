"""Retail raid finder Vile Flood from i1847b's positions.json (10 fights, 150-190 s): Vexhul's position and facing on each
of its events in the flood window, the 1294605 ticks with the victims' positions, and the bearing from Vexhul to each victim.
Game x = WCL y / 100, game y = WCL x / 100 (the swap the earlier scripts use)."""
import json, sys, math, collections
d = json.load(open(sys.argv[1]))
mode = sys.argv[2] if len(sys.argv) > 2 else "dump"
VEX = None
def gx(e): return e["y"] / 100.0
def gy(e): return e["x"] / 100.0
for f in d:
    t0 = f["t0"]
    evs = f["dmg"] + f["enemy_casts"]
    flood = [e for e in f["enemy_casts"] if e.get("abilityGameID") == 1294293]
    vex = flood[0]["sourceID"] if flood else None
    print(f"== {f['code']}#{f['fight']} Vexhul id {vex} flood casts {[(e['type'], round((e['timestamp']-t0)/1000,2)) for e in flood]}")
    # Vexhul's own position/facing samples (resourceActor 1 with source Vexhul)
    selfs = sorted([e for e in evs if e.get("sourceID") == vex and e.get("resourceActor") == 1 and "x" in e and 165 <= (e["timestamp"]-t0)/1000 <= 190],
                   key=lambda e: e["timestamp"])
    for e in selfs:
        t = (e["timestamp"] - t0) / 1000
        if mode == "dump" or (t >= 168):
            print(f"  vex {t:7.2f} {e['type']:10s} {e['abilityGameID']:8d} pos ({gx(e):.1f},{gy(e):.1f}) facing {e['facing']}")
    ticks = sorted([e for e in f["dmg"] if e.get("abilityGameID") == 1294605], key=lambda e: e["timestamp"])
    for e in ticks:
        t = (e["timestamp"] - t0) / 1000
        if "x" in e:
            b = math.atan2(gy(e) - 2.0, gx(e) - 605.0)
            r = math.hypot(gx(e) - 605.0, gy(e) - 2.0)
            print(f"  tick {t:7.2f} tgt {e['targetID']:4d} amt {e.get('amount',0):7d} pos ({gx(e):.1f},{gy(e):.1f}) bearing from (605,2) {math.degrees(b):7.1f} r {r:5.1f}")
        else:
            print(f"  tick {t:7.2f} tgt {e['targetID']:4d} amt {e.get('amount',0):7d} (no position)")

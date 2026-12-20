#!/usr/bin/env python3
"""The reference Arms (Farover, actor 4) in the first gather's stand window, from the Warcraft Logs cache of
Rq8vjW6TXLaMwYPA#1: damage taken by source and ability (amount + absorbed), swings landed/avoided, healing received by
spell and caster, defensive buff uptime, its own casts of defensives, and its position against the tank and the pack
(distance to the tank, to the pack centroid, and the side: in front of the tank or behind it).
Usage: ref_arms.py [FROM_S TO_S]   (default 31 61)"""
import math, os, sys
from collections import Counter, defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
SURV = "/home/accoleon/wowmidnight/docs/evidence/i1903-survival24"
GATH = "/home/accoleon/wowmidnight/docs/evidence/i1903-gather24"
sys.path[:0] = [SURV, GATH]
import wcl, refpos  # noqa: E402

T0, T1 = (float(sys.argv[1]), float(sys.argv[2])) if len(sys.argv) > 2 else (31.0, 61.0)
W = (int(wcl.FIGHT_START + T0 * 1000), int(wcl.FIGHT_START + T1 * 1000))
A, B = wcl.master()
ARMS, TANK = 4, 1
AVOID = {0: "miss", 7: "dodge", 8: "parry", 10: "immune"}
DEF = {118038: "Die by the Sword", 23920: "Spell Reflection", 386208: "Defensive Stance", 386164: "Battle Stance",
       202168: "Impending Victory", 34428: "Victory Rush", 97462: "Rallying Cry", 97463: "Rallying Cry buff",
       190456: "Ignore Pain", 383762: "Bitter Immunity", 32216: "Victorious"}


def nm(a):
    x = A.get(a)
    return wcl.PLAYERS.get(a) or (x["name"] if x else f"actor {a}")


def ab(s):
    return "Melee" if s == 1 else B.get(s, f"spell {s}")


dt, cov = wcl.events("DamageTaken", "Friendlies", W)
print(f"# reference Arms {T0:.0f}-{T1:.0f} s ({T1 - T0:.0f} s); damage-taken pages cover the window: {cov}")
c, sw = Counter(), Counter()
for e in dt:
    if e.get("targetID") != ARMS or e["type"] != "damage":
        continue
    k = f"{nm(e['sourceID'])} | {ab(e['abilityGameID'])}"
    c[k] += e.get("amount", 0) + e.get("absorbed", 0) + e.get("overkill", 0)
    if e["abilityGameID"] == 1:
        sw[(nm(e["sourceID"]), AVOID.get(e.get("hitType"), "landed"))] += 1
tot = sum(c.values())
print(f"damage taken {tot / 1e3:.0f}k ({tot / (T1 - T0) / 1e3:.0f}k/s):")
for k, v in c.most_common(12):
    print(f"  {k:45s} {v / (T1 - T0) / 1e3:7.1f}k/s")
print("melee swings on Arms:", dict(sw))

hl, covh = wcl.events("Healing", "Friendlies", W)
h = Counter()
for e in hl:
    if e.get("targetID") != ARMS or e["type"] not in ("heal", "absorbed"):
        continue
    h[f"{nm(e['sourceID'])} {ab(e['abilityGameID'])}{' (absorb)' if e['type'] == 'absorbed' else ''}"] += e.get("amount", 0)
print(f"healing received {sum(h.values()) / (T1 - T0) / 1e3:.0f}k/s (pages cover {covh}):")
for k, v in h.most_common(12):
    print(f"  {k:45s} {v / (T1 - T0) / 1e3:7.1f}k/s")

bev, _ = wcl.events("Buffs", "Friendlies", (W[0] - 120000, W[1]))
up = defaultdict(float); on = {}
for e in bev:
    if e.get("targetID") != ARMS:
        continue
    s, t = e["abilityGameID"], e["timestamp"]
    if e["type"] in ("applybuff", "refreshbuff"):
        on.setdefault(s, t)
    elif e["type"] == "removebuff":
        st = on.pop(s, W[0] - 120000)
        up[s] += max(0, min(t, W[1]) - max(st, W[0]))
for s, st in on.items():
    up[s] += max(0, W[1] - max(st, W[0]))
print("buff uptime on Arms in the window (defensives first):")
for s, v in sorted(up.items(), key=lambda x: (x[0] not in DEF, -x[1])):
    if v > 0 and (s in DEF or v / (W[1] - W[0]) > 0.2):
        print(f"  {s:8d} {ab(s):32s} {v / (W[1] - W[0]):.2f}")

cev, _ = wcl.events("Casts", "Friendlies", W)
casts = Counter(ab(e["abilityGameID"]) for e in cev if e.get("sourceID") == ARMS and e["type"] == "cast")
print("Arms casts in the window:", dict(casts.most_common()))

pos = refpos.load()


def at(key, t):
    tr = pos.get(key) or []
    best = min(tr, key=lambda r: abs(r[0] - t), default=None)
    return best if best and abs(best[0] - t) < 1.5 else None


enemies = [k for k in pos if not k.split(".")[0].isdigit() or int(k.split(".")[0]) not in wcl.PLAYERS]
print("t | Arms-tank yd | Arms-pack centroid yd | pack n | Arms side of the tank (deg off the tank's facing) | tank-pack centroid yd")
for t in range(int(T0), int(T1), 2):
    a, k = at(f"{ARMS}.0", t), at(f"{TANK}.0", t)
    if not a or not k:
        print(t, "no position"); continue
    pts = []
    for e in enemies:
        p = at(e, t)
        if p and p[5] and p[4] > 0 and math.hypot(p[1] - k[1], p[2] - k[2]) < 15:
            pts.append(p)
    cx = sum(p[1] for p in pts) / len(pts) if pts else k[1]
    cy = sum(p[2] for p in pts) / len(pts) if pts else k[2]
    ang = math.degrees(math.atan2(-(a[2] - k[2]), a[1] - k[1]) - k[3])
    ang = (ang + 180) % 360 - 180
    print(f"{t} | {math.hypot(a[1] - k[1], a[2] - k[2]):5.1f} | {math.hypot(a[1] - cx, a[2] - cy):5.1f} | {len(pts):2d} | "
          f"{ang:6.0f} | {math.hypot(k[1] - cx, k[2] - cy):5.1f}")

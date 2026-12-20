#!/usr/bin/env python3
"""Reference (Rq8vjW6TXLaMwYPA#1, +24 Den of Nalorakk) over the two gathers: per player first damage on the pack and
damage per second in the gather and the stack, distinct targets per 2-s bin, the pack's compaction around the tank,
the tank's path, facing and swings from behind, the creature casts and who answered them, the cast census.

Usage: ref_gather.py OUT.json"""
import bisect, json, math, os, sys
from collections import Counter, defaultdict
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903-survival24"))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wcl, refpos

WINDOWS = {"w1": {"lo": 10.0, "begin": 16.0, "stand": 31.0, "hi": 61.0},
           "w2": {"lo": 100.0, "begin": 107.0, "stand": 122.0, "hi": 152.0}}
P = refpos.load()
actors, abil = wcl.master()
owner = {a["id"]: a["petOwner"] for a in actors.values() if a.get("petOwner") in wcl.PLAYERS}
FR = set(wcl.PLAYERS) | set(owner)
name = lambda i: actors.get(i, {}).get("name", str(i))


def near(key, t, tol=1.0):
    v = P.get(key)
    if not v:
        return None
    i = bisect.bisect_left(v, [t])
    best = None
    for j in (i - 1, i):
        if 0 <= j < len(v) and abs(v[j][0] - t) <= tol and (best is None or abs(v[j][0] - t) < abs(best[0] - t)):
            best = v[j]
    return best


def bearing_off(tx, ty, tf, ax, ay):
    """degrees between the unit's facing and the direction to (ax, ay); facing = atan2(-dy, dx) in log coordinates."""
    a = math.atan2(-(ay - ty), ax - tx)
    return abs(math.degrees((tf - a + math.pi) % (2 * math.pi) - math.pi))


def analyse(W):
    lo, hi, beg, st = W["lo"], W["hi"], W["begin"], W["stand"]
    win = (wcl.FIGHT_START + int(lo * 1000), wcl.FIGHT_START + int(hi * 1000))
    dd, cov = wcl.events("DamageDone", "Friendlies", win)
    dt, cov2 = wcl.events("DamageTaken", "Friendlies", win)
    ce, cov3 = wcl.events("Casts", "Friendlies", win)
    ee, cov4 = wcl.events("Casts", "Enemies", win)
    ints, _ = wcl.events("Interrupts", "Friendlies", (win[0], win[1] + 5000))
    deaths, _ = wcl.events("Deaths", "Enemies", (win[0] - 200000, win[1]))
    out = {"coverage": [cov, cov2, cov3, cov4]}
    died = {}
    for e in deaths:
        died[f'{e["targetID"]}.{e.get("targetInstance", 0)}'] = wcl.fight_s(e["timestamp"])
    # (a) damage
    pl = {p: {"first": None, "gather": 0, "stack": 0, "bins": defaultdict(set), "dmg_bins": defaultdict(float)}
          for p in wcl.PLAYERS}
    pack = set()
    firsthit = {}
    for e in dd:
        if e["type"] == "damage" and e.get("targetID") not in FR and e.get("sourceID") in FR:
            k = f'{e["targetID"]}.{e.get("targetInstance", 0)}'
            firsthit.setdefault(k, wcl.fight_s(e["timestamp"]))
    pre, _ = wcl.events("DamageDone", "Friendlies", (wcl.FIGHT_START, win[0]))
    seen_before = {f'{e["targetID"]}.{e.get("targetInstance", 0)}' for e in pre if e["type"] == "damage"}
    newpack = {k for k, t in firsthit.items() if t >= beg - 1 and k not in seen_before}
    out["new_pack"] = len(newpack)
    for e in dd:
        if e["type"] != "damage" or e.get("targetID") in FR:
            continue
        a = actors.get(e["targetID"])
        if not a or a["type"] == "Player":
            continue
        src = e["sourceID"]
        own = src if src in wcl.PLAYERS else owner.get(src)
        if own is None:
            continue
        t = wcl.fight_s(e["timestamp"])
        k = f'{e["targetID"]}.{e.get("targetInstance", 0)}'
        pack.add(k)
        amt = e.get("amount", 0) + e.get("absorbed", 0)
        p = pl[own]
        if k in newpack:
            if p["first"] is None:
                p["first"] = t
            if beg <= t < st:
                p["gather"] += amt
            elif st <= t < st + 30:
                p["stack"] += amt
        b = int((t - lo) // 2)
        p["bins"][b].add(k)
        p["dmg_bins"][b] += amt
    out["players"] = {}
    nb = int((hi - lo) // 2)
    for pid, p in pl.items():
        out["players"][wcl.PLAYERS[pid]] = {
            "first_rel": None if p["first"] is None else round(p["first"] - st, 1),
            "gather_dps": round(p["gather"] / (st - beg)), "stack_dps": round(p["stack"] / 30),
            "targets_2s": [len(p["bins"].get(b, ())) for b in range(nb)],
            "dps_2s": [round(p["dmg_bins"].get(b, 0) / 2) for b in range(nb)]}
    # pack compaction around the tank
    comp = []
    for b in range(nb):
        t = lo + 2 * b + 1
        tk = near("1.0", t, 1.0)
        pts = []
        for k in pack:
            if died.get(k, 1e9) < t:
                continue
            s = near(k, t, 1.0)
            if s and s[4] > 0:
                pts.append((s[1], s[2]))
        row = {"t": t, "n": len(pts)}
        if pts:
            cx, cy = sum(x for x, y in pts) / len(pts), sum(y for x, y in pts) / len(pts)
            row["spread"] = round(sum(math.hypot(x - cx, y - cy) for x, y in pts) / len(pts), 1)
            if tk:
                ds = [math.hypot(x - tk[1], y - tk[2]) for x, y in pts]
                row["within8_tank"] = sum(d <= 8 for d in ds)
                row["mean_to_tank"] = round(sum(ds) / len(ds), 1)
                near_pts = [(x, y) for (x, y), d in zip(pts, ds) if d <= 10]
                row["front_share_10yd"] = round(sum(bearing_off(tk[1], tk[2], tk[3], x, y) <= 90 for x, y in near_pts)
                                                / len(near_pts), 2) if near_pts else None
        comp.append(row)
    out["compaction"] = comp
    # (b) tank path and swings
    path = []
    prev = None
    for s in range(int(lo), int(hi)):
        r = near("1.0", s + 0.5, 0.6)
        if r:
            moved = round(math.hypot(r[1] - prev[1], r[2] - prev[2]), 1) if prev else None
            path.append([s, round(r[1], 1), round(r[2], 1), round(math.degrees(r[3]) % 360), moved])
            prev = r
    out["tank_path"] = path
    sw = []
    for e in dt:
        if e.get("targetID") != 1 or e.get("abilityGameID") != 1 or e.get("sourceID") in FR or e["type"] != "damage":
            continue
        t = wcl.fight_s(e["timestamp"])
        tk = (t, e["x"] / 100, e["y"] / 100, e["facing"] / 100) if "x" in e and e.get("resourceActor") == 2 else near("1.0", t, 0.5)
        at = near(f'{e["sourceID"]}.{e.get("sourceInstance", 0)}', t, 1.0)
        off = bearing_off(tk[1], tk[2], tk[3], at[1], at[2]) if tk and at else None
        sw.append([round(t, 2), name(e["sourceID"]), e.get("hitType"), None if off is None else round(off)])
    out["swings"] = sw
    # (c) creature casts
    casts = []
    for e in ee:
        if e["type"] not in ("begincast", "cast"):
            continue
        t = wcl.fight_s(e["timestamp"])
        k = f'{e["sourceID"]}.{e.get("sourceInstance", 0)}'
        s = (t, e["x"] / 100, e["y"] / 100) if "x" in e and e.get("resourceActor") == 1 else near(k, t, 1.5)
        tk = near("1.0", t, 1.0)
        intr = [(round(wcl.fight_s(i["timestamp"]), 1), name(i["sourceID"]), abil.get(i["abilityGameID"]))
                for i in ints if i["targetID"] == e["sourceID"] and i.get("targetInstance", 0) == e.get("sourceInstance", 0)
                and 0 <= i["timestamp"] - e["timestamp"] <= 4000 and i["type"] == "interrupt"]
        casts.append({"t": round(t, 1), "caster": name(e["sourceID"]), "inst": e.get("sourceInstance", 0),
                      "spell": abil.get(e["abilityGameID"], e["abilityGameID"]), "type": e["type"],
                      "to_tank_yd": round(math.hypot(s[1] - tk[1], s[2] - tk[2]), 1) if s and tk else None,
                      "interrupted": intr})
    out["enemy_casts"] = casts
    # caster distance to tank over time (Earthwhisper Tender and every unit that cast)
    tr = {}
    for k in {f'{e["sourceID"]}.{e.get("sourceInstance", 0)}' for e in ee}:
        row = []
        for b in range(nb):
            t = lo + 2 * b + 1
            s, tk = near(k, t, 1.0), near("1.0", t, 1.0)
            row.append(None if not (s and tk) or died.get(k, 1e9) < t else round(math.hypot(s[1] - tk[1], s[2] - tk[2])))
        tr[f"{name(int(k.split('.')[0]))} {k}"] = {"to_tank": row, "died": died.get(k)}
    out["caster_track"] = tr
    out["interrupts"] = [[round(wcl.fight_s(i["timestamp"]), 1), i["type"], name(i["sourceID"]), abil.get(i["abilityGameID"]),
                          name(i["targetID"]), abil.get(i.get("extraAbilityGameID"))] for i in ints
                         if lo <= wcl.fight_s(i["timestamp"]) < hi]
    # (d) census
    cen = defaultdict(Counter)
    last = {}
    for e in ce:
        if e["type"] != "cast" or e.get("sourceID") not in wcl.PLAYERS:
            continue
        nm = abil.get(e["abilityGameID"], str(e["abilityGameID"]))
        if nm == "Gift of the Ox":
            continue
        t = e["timestamp"]
        k = (e["sourceID"], nm)
        if k in last and t - last[k] < 250:
            continue
        last[k] = t
        cen[wcl.PLAYERS[e["sourceID"]]][f"{nm}|{e['abilityGameID']}"] += 1
    out["census"] = {k: dict(v) for k, v in cen.items()}
    out["census_minutes"] = (hi - lo) / 60
    return out


res = {w: analyse(W) | {"W": W} for w, W in WINDOWS.items()}
json.dump(res, open(sys.argv[1], "w"), indent=0)
for w, r in res.items():
    print(w, r["coverage"])
    for p, v in r["players"].items():
        print(" ", p, v["first_rel"], v["gather_dps"], v["stack_dps"], v["targets_2s"])
    for c in r["compaction"]:
        print("  ", c)
    sw = r["swings"]
    beh = [s for s in sw if s[3] is not None and s[3] > 90]
    print("  swings", len(sw), "known", sum(s[3] is not None for s in sw), "behind", len(beh))

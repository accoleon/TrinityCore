#!/usr/bin/env python3
"""measure.py REFDIR LABEL=DIR ...: Nalorakk's first pulls of each wave (DIR holds Server.log and bots-events.sqlite) beside the +24 reference kill.
Casts and their seconds, damage taken (absorbs included) a second by ability, deaths, the lane at each Onslaught, healer mana, damage a second per
specialization on him, and the world updates of 200 ms or more near each death. The second letter of a party's suffix gives its key: a to h +24, i to l +20.
Damage and casts are counted to a party's first death or the pull's end, so a dead member's missing hits do not lower them."""
import collections as C, glob, json, math, os, re, statistics as S, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ours import load, role
AB = {1: "melee", 1242887: "Echoing Maul", 1297793: "Overwhelming Onslaught", 1297797: "Forceful Slam", 1243408: "Echoing Fury", 1255577: "Spectral Slash", 1262253: "scream"}
CAST = {0: "Echoing Maul", 1: "Overwhelming Onslaught", 2: "Forceful Slam", 3: "Fury of the War God"}
CID = {1242860: 0, 1297792: 1, 1297797: 2, 1243002: 3}
SP = {"Monk-Brewmaster": "Brew", "Shaman-Restoration": "Resto", "Druid-Feral": "Feral", "Warrior-Arms": "Arms", "Rogue-Outlaw": "Outlaw"}
med = lambda v: S.median(v) if v else float("nan")
def lane(p, z, u, a0=-1.5, a1=9.5):
    a = max(a0, min(a1, (p[0]-z[0])*u[0]+(p[1]-z[1])*u[1])); return math.dist(p, (z[0]+u[0]*a, z[1]+u[1]*a))
def ref():
    d = json.load(open(glob.glob(sys.argv[1] + "/24-Rq8*.json")[0])); boss = [e["sourceID"] for e in d["bossf"] if e["type"] == "begincast" and e["abilityGameID"] == 1297792][0]
    t0 = min(e["timestamp"] for e in d["bossf"] if e["type"] == "begincast" and e["abilityGameID"] == 1242860) - 5000; end = d["win"][1]; L = (end - t0) / 1000
    cs = C.defaultdict(list)
    for e in d["bossf"]:
        if e["sourceID"] != boss or e["abilityGameID"] not in CID: continue
        if e["type"] == ("cast" if e["abilityGameID"] == 1243002 else "begincast"): cs[CID[e["abilityGameID"]]].append((e["timestamp"] - t0) / 1000)
    names = {a["id"]: a.get("name") for a in d["actors"]}; BOSS = {i for i, n in names.items() if n in ("Nalorakk", "Echo of Nalorakk", "Zul'jarra")}
    dm = C.Counter()
    for e in d["taken"]:
        if e["type"] == "damage" and e["abilityGameID"] in AB and e["sourceID"] in BOSS and t0 <= e["timestamp"] <= end and e.get("targetID") in d["players"]: dm[AB[e["abilityGameID"]]] += e.get("amount", 0) + (e.get("absorbed") or 0)
    return d, L, cs, {k: v / L / 1e3 for k, v in dm.items()}
RD, RL, RC, RT = ref()
print(f"reference +24: {RL:.0f} s"); [print("  ", CAST[k], [round(x, 1) for x in v]) for k, v in sorted(RC.items())]
for a in sys.argv[2:]:
    lab, w = a.split("=", 1); import sqlite3
    db = w + "/bots-events.sqlite"; con = sqlite3.connect(f"file:{db}?mode=ro", uri=True); run = int(open(w + "/run.txt").read()) if os.path.exists(w + "/run.txt") else con.execute("select max(run_id) from encounter").fetchone()[0]
    P = {}
    for p in load(db, run, "Nalorakk", ("Combat.damage", "Combat.death", "Group.pull", "Combat.heal", "Combat.timeline", "Combat.knockback", "Combat.rotation")):
        if p["len"] > 3: P.setdefault(p["inst"], p)
    at = C.defaultdict(list)
    for t, pl in con.execute("select t,payload from event where run_id=? and feature='timeline' and type='enemy_cast_begin' and payload like '%\"spell\":1297792,%'", (run,)):
        e = json.loads(pl); at[e["instance_id"]].append((t, e["caster_x"], e["caster_y"]))
    eng = {}; casts = C.defaultdict(list); echo = C.defaultdict(dict); slash = C.Counter(); lanes = C.defaultdict(list); ticks = []; sl = C.defaultdict(list)
    for l in open(w + "/Server.log", errors="replace"):
        q = re.search(r"BOTPERF_STALL (\S+)(?: map=\d+)? end_ms=(\d+) wall_ms=(\d+)", l)
        if q:
            if q[1] == "world_tick": ticks.append((int(q[2]), int(q[3])))
            continue
        m = re.search(r"\[(\d+)\] i(\d+) (.*)", l)
        if not m: continue
        t, i, s = int(m[1]), int(m[2]), m[3]
        if "Nalorakk: engaged by" in s and i not in eng: eng[i] = t; echo[i] = {}
        if i not in eng or i not in P: continue
        k = (t - eng[i]) / 1000; p = P[i]
        if k > p["len"]: continue
        q = re.search(r"cycle step \d+ \((\d)\) starts", s)
        if q: casts[i].append((int(q[1]), k))
        q = re.search(r"mark expires on \w+ at \(([\d.-]+), ([\d.-]+)\).*Echo of Nalorakk (\S+)$", s)
        if q: echo[i][q[3]] = (float(q[1]), float(q[2]), k)
        q = re.search(r"Echo of Nalorakk (\S+) vanishes", s)
        if q: echo[i].pop(q[1], None)
        if "Spectral Slash" in s: slash[i] += 1; sl[i].append(k)
        q = re.search(r"Zul'jarra leaps behind (\w+) to \(([\d.-]+), ([\d.-]+)\)", s)
        if q:
            z = (float(q[2]), float(q[3])); g = [g for g, v in p["who"].items() if v[0] == q[1]]
            r = [e for e in at[i] if abs((e[0] - p["o"]) / 1000 - k) < 1.5]
            if r and echo[i]:
                b = r[0][1:]; n = math.dist(b, z) or 1; u = ((z[0]-b[0])/n, (z[1]-b[1])/n)
                lanes[i].append((k, len(echo[i]), min(lane(v[:2], z, u) for v in echo[i].values())))
    for key in (24, 20):
        Q = [p for p in P.values() if (p["tag"][1] < "i") == (key == 24)]
        if not Q: continue
        kills = [p for p in Q if p["result"] == "kill"]
        print(f"\n== {lab} run {run} +{key}: {len(kills)} of {len(Q)} killed, {sorted(round(p['len']) for p in kills)} s, median {med([p['len'] for p in kills]):.0f}; wipes {sorted(round(p['len']) for p in Q if p['result'] != 'kill')} s; {sum(len(p['deaths']) for p in Q)} deaths, first at {sorted(round(p['deaths'][0][1]) for p in Q if p['deaths'])} s")
        for p in sorted(Q, key=lambda p: p["tag"]):
            print(f"   {p['tag']} {p['result']} {p['len']:.0f} s, {len(p['who'])} members: " + "; ".join(f"{t:.0f} s {role(p, g)} {AB.get(s, s) or 'melee'}/{k}" for g, t, s, k in p["deaths"]))
        off = C.defaultdict(list); n = C.Counter(); full = 0
        for p in Q:
            full += p["len"]
            for k, t in casts[p["inst"]]: n[k] += 1
            x = C.Counter()
            for k, t in casts[p["inst"]]:
                if x[k] < len(RC[k]): off[k].append(t - RC[k][x[k]])
                x[k] += 1
        for k in CAST: print(f"   {CAST[k]:23} casts/min {n[k]/full*60:5.2f} ref {len(RC[k])/RL*60:5.2f}, starts against the reference's {med(off[k]):+5.1f} s (extremes {min(off[k], default=0):+.1f} {max(off[k], default=0):+.1f})")
        dm = C.Counter(); sec = 0; hits = C.defaultdict(list)
        for p in Q:
            end = min([p["len"]] + [d[1] for d in p["deaths"]]); sec += end
            for t, g, f, ty, x, y, d in p["ev"]:
                if ty == "taken" and 0 <= t <= end and d.get("source") in ("Nalorakk", "Echo of Nalorakk", "Zul'jarra") and (d.get("spell") or 1) in AB:
                    v = (d.get("damage") or 0) + (d.get("absorbed") or 0); dm[AB[d.get("spell") or 1]] += v
        for a in AB.values(): print(f"   {a:23} {dm[a]/sec/1e3:7.1f}k/s taken, ref {RT.get(a, 0):7.1f}k/s, ratio {dm[a]/sec/1e3/RT[a] if RT.get(a) else float('nan'):.2f}")
        for lo, hi in ((1, 3), (4, 6), (7, 20)):
            v = [r[2] for p in Q for r in lanes[p["inst"]] if lo <= r[1] <= hi]
            print(f"   lane with {lo}-{hi} Echoes: n {len(v)}, median {med(v):.1f} yd, under 4.5 yd {sum(x < 4.5 for x in v)}, under 3 {sum(x < 3 for x in v)}")
        print(f"   Spectral Slash hits {sum(slash[p['inst']] for p in Q)} in {full:.0f} s ({sum(slash[p['inst']] for p in Q)/full*60:.2f}/min)")
        dps = C.defaultdict(list); mana = []
        for p in Q:
            b = C.Counter(); e = min([p["len"]] + [d[1] for d in p["deaths"]]); m = []
            for t, g, f, ty, x, y, d in p["ev"]:
                if 0 <= t <= e and f == "Combat.damage" and ty in ("done", "white", "pet_white") and d.get("target_entry") == 246404: b[role(p, g)] += d.get("amount") or d.get("original") or 0
                if d.get("healer_mana_pct") is not None and 0 <= t <= p["len"]: m.append(round(d["healer_mana_pct"]))
            for r, v in b.items(): dps[r].append(v / e / 1e3)
            mana.append(f"{p['tag']} {m[0] if m else '-'}>{m[-1] if m else '-'}")
        print("   damage on him to the first death, k/s, median of parties:", {r: round(med(v)) for r, v in sorted(dps.items())}, "sum", round(sum(med(v) for v in dps.values()))); print("   healer mana %:", ", ".join(mana))
        near = [(p["tag"], round(d[1]), wall) for p in Q for d in p["deaths"] for te, wall in ticks if p["inst"] in eng and abs(te - (eng[p["inst"]] + d[1] * 1000)) < 3000 and wall >= 200]
        print("   world updates of 200 ms or more within 3 s of a death:", near)
    span = [(eng[i], eng[i] + p["len"] * 1000) for i, p in P.items() if i in eng]
    inp = [w_ for te, w_ in ticks if any(a <= te <= b for a, b in span)]
    print(f"   {lab}: world updates of 150 ms or more during the pulls {len(inp)}, of 200 {sum(x >= 200 for x in inp)}, of 300 {sum(x >= 300 for x in inp)}, longest {max(inp, default=0)}")

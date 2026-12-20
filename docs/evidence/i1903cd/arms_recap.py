#!/usr/bin/env python3
"""Arms in the first gather's stand window (the tank's chain 12 'stand' row to +30 s, cut at the Arms death), per party:
damage taken by source and ability (original = after mitigation, before absorbs), swings landed/avoided and from behind,
the Arms distance to the tank and to the nearest member, threat-ceiling rows, defensive casts, and the last 8 s before
the death. Then the pooled table and the creature melee split per victim (does the tank hold the pack?).
Usage: arms_recap.py DB RUN:SUF,SUF,... ..."""
import json, math, sqlite3, sys
from collections import Counter, defaultdict

DEF = {118038: "Die by the Sword", 23920: "Spell Reflection", 386208: "Defensive Stance", 202168: "Impending Victory",
       34428: "Victory Rush", 97462: "Rallying Cry", 190456: "Ignore Pain", 386164: "Battle Stance", 383762: "Bitter Immunity",
       6544: "Heroic Leap", 3411: "Intervene", 1160: "Demoralizing Shout", 5246: "Intimidating Shout"}
TANKC = {115181: "Breath of Fire", 121253: "Keg Smash", 115546: "Provoke", 116847: "Rushing Jade Wind", 119582: "Purifying Brew"}
SPELLN = {0: "Melee", 1241214: "Earth Bolt", 124255: "Stagger"}
args = sys.argv[1:]
con = sqlite3.connect(f"file:{args[0]}?mode=ro", uri=True)
names = {g: nm for g, nm in con.execute("select guid,name from bot")}
byname = {nm: g for g, nm in names.items()}
P = Counter(); PD = Counter(); swing = Counter(); behind = Counter(); deaths = []; nparty = 0; alive_s = 0.0
HR = Counter()
vict = defaultdict(Counter)  # creature -> victim role -> swings (landed or avoided)
defc = Counter(); tankc = Counter(); dist_all = []; ceil = Counter()


def find(base, suf):
    for n in (base + suf, base[:12 - len(suf)] + suf, base[:10] + suf, base[:11 - len(suf)] + suf):
        if n in byname:
            return byname[n]
    for g, nm in names.items():
        if nm.endswith(suf) and nm.startswith(base[:6]):
            return g


def pos(run, g, a, b):
    return [(t, x, y) for t, x, y in con.execute(
        "select t,x,y from event where run_id=? and guid=? and t between ? and ? and x is not null order by t", (run, g, a, b))]


def at(tr, t):
    best = None
    for tt, x, y in tr:
        if best is None or abs(tt - t) < abs(best[0] - t):
            best = (tt, x, y)
    return best if best and abs(best[0] - t) < 1500 else None


for spec in args[1:]:
    run, sufs = spec.split(":")
    run = int(run)
    for suf in sufs.split(","):
        role = {find(b, suf): r for b, r in (("Viadok", "tank"), ("Kukokarn", "healer"), ("Tuflashor", "feral"),
                                              ("Tretrarreis", "arms"), ("Saedragliax", "outlaw"))}
        tank = [g for g, r in role.items() if r == "tank"][0]
        arms = [g for g, r in role.items() if r == "arms"][0]
        st = None
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t", (run, tank)):
            d = json.loads(p)
            if d.get("chain") == 12 and d.get("result") == "stand":
                st = t; break
        if not st:
            print(f"{run}:{suf} no stand"); continue
        nparty += 1
        end = st + 30000
        death = con.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t between ? and ?", (run, arms, st, end)).fetchone()[0]
        tdeath = con.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t between ? and ?", (run, tank, st - 3000, end)).fetchone()[0]
        cut = death or end
        alive_s += (cut - st) / 1000
        c = Counter(); last = Counter(); hp = {}
        for t, x, y, p in con.execute("select t,x,y,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? order by t", (run, arms, st, cut)):
            d = json.loads(p)
            k = f"{d['source']} | {SPELLN.get(d['spell'], d['spell'])}"
            c[k] += d["original"]
            if death and t >= death - 8000:
                last[k] += d["original"]
            if d["spell"] == 0:
                swing[d["source"]] += 1
                if not d.get("front", True):
                    behind[d["source"]] += 1
            hp[int((t - st) // 1000)] = round(100 * d["hp"] / max(1, d["max_hp"]))
        for g, pl in con.execute("select guid,payload from event where run_id=? and feature='heal' and type='done' and t between ? and ? and json_extract(payload,'$.target')=?", (run, st, cut, names[arms])):
            d = json.loads(pl)
            HR[("self " if g == arms else names[g][:-len(suf)] + " ") + str(d["spell"])] += d.get("effective", 0) + d.get("absorbed", 0)
        P.update(c)
        PD.update(last)
        # creature melee by victim role (all members), stand window
        for g, r in role.items():
            for (p,) in con.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? and json_extract(payload,'$.spell')=0", (run, g, st, min(end, tdeath or end))):
                d = json.loads(p)
                vict[d["source"]][r] += 1
        for (p,) in con.execute("select payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?", (run, arms, st - 5000, cut)):
            s = json.loads(p)["spell"]
            if s in DEF:
                defc[DEF[s]] += 1
        for (p,) in con.execute("select payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?", (run, tank, st, cut)):
            s = json.loads(p)["spell"]
            if s in TANKC:
                tankc[TANKC[s]] += 1
        for (p,) in con.execute("select payload from event where run_id=? and guid=? and feature='target' and type='threat_hold' and t between ? and ?", (run, arms, st, cut)):
            ceil[json.loads(p)["what"]] += 1
        ta, tt = pos(run, arms, st, cut), pos(run, tank, st - 1500, cut + 1500)
        ds = []
        for sec in range(0, int((cut - st) / 1000), 2):
            a, b = at(ta, st + sec * 1000), at(tt, st + sec * 1000)
            if a and b:
                ds.append(round(math.hypot(a[1] - b[1], a[2] - b[2]), 1))
        dist_all += ds
        tot = sum(c.values())
        print(f"{run}:{suf} arms {'dies %.1f s' % ((death - st) / 1000) if death else 'lives'} after the stand "
              f"(tank {'dies %.1f s' % ((tdeath - st) / 1000) if tdeath else 'lives'}); taken {tot / 1e3:.0f}k "
              f"({tot / max(1, (cut - st)) :.0f}k/s); hp% {[hp.get(i) for i in range(0, 30, 2)]}")
        print("    arms-tank yd per 2 s:", ds)
        print("    top:", ", ".join(f"{k} {v / 1e3:.0f}k" for k, v in c.most_common(6)))
        if death:
            print("    last 8 s:", ", ".join(f"{k} {v / 1e3:.0f}k" for k, v in last.most_common(5)))
        if death:
            deaths.append((death - st) / 1000)
print(f"\n{nparty} parties, Arms deaths in the window {len(deaths)} at {sorted(deaths)}; Arms alive {alive_s:.0f} s pooled")
print("Arms damage taken (after mitigation, before absorbs) per alive second, pooled:")
for k, v in P.most_common(14):
    print(f"  {k:45s} {v / alive_s / 1e3:7.1f}k/s")
if deaths:
    print("last 8 s before the Arms death, per death:")
    for k, v in PD.most_common(8):
        print(f"  {k:45s} {v / len(deaths) / 1e3:7.0f}k")
print("healing received by Arms per alive second:", ", ".join(f"{k} {v / alive_s / 1e3:.1f}k" for k, v in HR.most_common(12)))
print("Arms melee swings received by source (from behind):", ", ".join(f"{k} {v} ({behind[k]})" for k, v in swing.most_common()))
print("creature swings by victim role in the stand window (until the tank dies):")
for k, v in sorted(vict.items(), key=lambda x: -sum(x[1].values())):
    print(f"  {k:28s} " + ", ".join(f"{r} {n}" for r, n in v.most_common()))
print("Arms defensives cast (stand -5 s to cut):", dict(defc))
print("tank threat casts in the window:", dict(tankc))
print("Arms threat_hold rows:", dict(ceil))
if dist_all:
    s = sorted(dist_all)
    print(f"Arms-to-tank distance: median {s[len(s) // 2]} yd, p25 {s[len(s) // 4]}, p75 {s[3 * len(s) // 4]}")

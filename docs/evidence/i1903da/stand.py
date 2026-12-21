#!/usr/bin/env python3
"""The first gather's stand (chain 12) per party: kills (Group.pull.kill) by +15/+30/+45 s, members alive at +15/+30/+60 s,
each death (s from the stand, spec, killer, max health at death), the Starvation Effigies (summon s, its distance to the tank
first party damage on it, dead s, time to die) and Insatiable Hunger 1238801 casts completed by Effigies before the first Effigy dies, and its applications on members (the 60 yd cast reaches only members within 60 yd) from -10 to +30 s.
Usage: stand.py DB RUN [--level 24|2]"""
import collections, json, math, sqlite3, statistics, sys
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = {g: n for g, n in c.execute("select guid,name from bot")}
SPEC = {"Viadok": "Brewmaster", "Kukokarn": "Restoration", "Tuflashor": "Feral", "Tretrarrei": "Arms", "Saedraglia": "Outlaw"}
EFFIGY, SPIRIT = 245567, 245855
med = lambda v: statistics.median(v) if v else None
f1 = lambda x: "-" if x is None else f"{x:.1f}"
level = {}
for p, in c.execute("select payload from event where run_id=? and type='keystone' and json_extract(payload,'$.result')='holder'", (run,)):
    d = json.loads(p); level[d["group"]] = d["level"]
stand = {}
for g, t, p in c.execute("select guid,t,payload from event where run_id=? and type='chain' and json_extract(payload,'$.result')='stand' "
                         "and json_extract(payload,'$.chain')=12 order by t", (run,)):
    d = json.loads(p)
    if d["group"] in {v["group"] for v in stand.values()}:
        continue
    stand[names.get(g, "?")[-2:]] = {"t": t, "tank": g, "group": d["group"]}
began = {names.get(g, "?")[-2:]: json.loads(p)["group"] for g, p in c.execute(
    "select guid,payload from event where run_id=? and type='chain' and json_extract(payload,'$.result')='begin' and json_extract(payload,'$.chain')=12", (run,))}
members = collections.defaultdict(list)
for g, n in names.items():
    if n[:-2] in SPEC:
        members[n[-2:]].append(g)
deaths = collections.defaultdict(list)
for g, t, p in c.execute("select guid,t,payload from event where run_id=? and type='died'", (run,)):
    deaths[g].append((t, json.loads(p)))
pos = lambda g, a, b: [(t, x, y) for t, x, y in c.execute("select t,x,y from event where run_id=? and guid=? and x is not null and t between ? and ? order by t", (run, g, a, b))]
def at(rows, t, tol=1500):
    best = min(rows, key=lambda r: abs(r[0] - t), default=None)
    return best if best and abs(best[0] - t) <= tol else None
for lv in sorted({level.get(v["group"]) for v in stand.values()}, reverse=True):
    sel = {s: v for s, v in stand.items() if level.get(v["group"]) == lv}
    nobegin = sorted(s for s, g in began.items() if level.get(g) == lv and s not in sel)
    print(f"\n==== key +{lv}: {len(sel)} parties at the first stand ({','.join(sorted(sel))}); no stand: {','.join(nobegin) or '-'}")
    print("party  kills15 kills30 kills45  alive15 alive30 alive60  effigy1: summon_s first_hit_s dead_s ttd_s IH_casts IH_on_members(-10..+30)  deaths (s spec killer maxhp)")
    agg = collections.defaultdict(list)
    for sfx in sorted(sel):
        st, grp, tank = sel[sfx]["t"], sel[sfx]["group"], sel[sfx]["tank"]
        inst = c.execute("select json_extract(payload,'$.instance_id') from event where run_id=? and type='chain' and json_extract(payload,'$.group')=? limit 1", (run, grp)).fetchone()[0]
        kills = [(t, json.loads(p)["entry"]) for t, p in c.execute("select t,payload from event where run_id=? and type='kill' and feature='pull' and json_extract(payload,'$.group')=? and t between ? and ?", (run, grp, st, st + 120000))]
        k = [sum(1 for t, e in kills if t <= st + s * 1000 and e != EFFIGY) for s in (15, 30, 45)]
        alive = [sum(1 for g in members[sfx] if not any(st - 60000 <= t <= st + s * 1000 for t, _ in deaths[g])) for s in (15, 30, 60)]
        summ = [t for (t,) in c.execute("select t from event where run_id=? and type='enemy_cast' and json_extract(payload,'$.spell')=1238760 and json_extract(payload,'$.instance_id')=? and t between ? and ? order by t", (run, inst, st - 25000, st + 60000))]
        ek = sorted(t for t, e in [(t, json.loads(p)["entry"]) for t, p in c.execute("select t,payload from event where run_id=? and type='kill' and feature='pull' and json_extract(payload,'$.group')=? and t between ? and ?", (run, grp, st - 25000, st + 120000))] if e == EFFIGY)
        e1 = summ[0] if summ else None
        dead1 = next((t for t in ek if e1 is not None and t >= e1), None)
        ih = c.execute("select count(*) from event where run_id=? and type='enemy_cast' and json_extract(payload,'$.spell')=1238801 and json_extract(payload,'$.instance_id')=? and t between ? and ?", (run, inst, (e1 or st) - 1, dead1 or st + 60000)).fetchone()[0]
        yd = None
        if e1 is not None:
            q = ",".join("?" * len(members[sfx]))
            fd = c.execute(f"select min(t) from event where run_id=? and guid in ({q}) and type='done' and json_extract(payload,'$.target_entry')=? and t>=?",
                           (run, *members[sfx], EFFIGY, e1)).fetchone()[0]
            yd = (fd - st) / 1000 if fd and (not dead1 or fd <= dead1) else None
        ttd = (dead1 - e1) / 1000 if dead1 and e1 else None
        q = ",".join("?" * len(members[sfx]))
        iha = c.execute(f"select count(*) from event where run_id=? and guid in ({q}) and type='applied' and json_extract(payload,'$.aura')=1238801 "
                        "and t between ? and ?", (run, *members[sfx], st - 10000, st + 30000)).fetchone()[0]
        agg["iha"].append(iha)
        for i, s in enumerate((15, 30, 45)):
            agg[f"k{s}"].append(k[i])
        for i, s in enumerate((15, 30, 60)):
            agg[f"a{s}"].append(alive[i])
        if ttd is not None:
            agg["ttd"].append(ttd)
        agg["ih"].append(ih)
        ds = []
        for g in members[sfx]:
            for t, d in deaths[g]:
                if st - 30000 <= t <= st + 60000:
                    ds.append((t, f"{(t - st) / 1000:+.0f} {SPEC[names[g][:-2]]} {d.get('killer_name', '?')[:16]} {d.get('bot_max_hp', 0) / 1e6:.2f}M"))
        print(f"{sfx:5s} {k[0]:7d} {k[1]:7d} {k[2]:7d}  {alive[0]:7d} {alive[1]:7d} {alive[2]:7d}  {f1((e1 - st) / 1000 if e1 else None):>15s} {f1(yd):>7s} "
              f"{f1((dead1 - st) / 1000 if dead1 else None):>6s} {f1(ttd):>5s} {ih:8d} {iha:6d}  " + "; ".join(x for _, x in sorted(ds)))
    n = len(sel)
    if n:
        print(f"median kills +15/+30/+45: {med(agg['k15'])} / {med(agg['k30'])} / {med(agg['k45'])}; members alive mean +15/+30/+60: "
              + " / ".join(f"{statistics.mean(agg[f'a{s}']):.2f}" for s in (15, 30, 60))
              + f"; first Effigy time to die median {f1(med(agg['ttd']))} s ({len(agg['ttd'])} of {n} died by +60 s... and within +120 s); Insatiable Hunger casts before it died, median {med(agg['ih'])}; Insatiable Hunger applications on members -10..+30 s, median {med(agg['iha'])}")

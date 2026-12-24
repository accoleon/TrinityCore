#!/usr/bin/env python3
"""Per key of a wave, over the second gather: the tank at the first Starvation Effigy, the channels of Feast of Misery the Spirit of Hunger
begins, the shaman's damage on Effigies, the members held at spawn 11000593 and whether it woke, deaths up to second 300.
usage: ci_keys.py LABEL=DB:RUN ...      h0 = the Spirit's first hit after 100 s"""
import collections, json, math, random, sqlite3, statistics as st, sys
FEAST, SPOT, SPAWN = 1238725, (4248.94, -5165.72), '"spawn_id":11000593'
SPIRIT = "(select id from unit where name='Spirit of Hunger')"
def wave(db, run):
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    q = lambda s, *x: c.execute(s, x).fetchall()
    nm = dict(q("select guid,name from bot")); out = {}
    for inst, s0 in q("select instance_id,started_ms from keystone_run where run_id=? order by party", run):
        gs = [g for g, in q("select distinct guid from member_sample where run_id=? and instance_id=?", run, inst)]
        who = {nm[g][:4]: g for g in gs}; tank, sham = who["Kedr"], who["Goug"]; key = nm[tank][-2:]
        h = q(f"select min(t) from damage_done where run_id=? and instance_id=? and t>? and target in {SPIRIT}", run, inst, s0 + 100000)[0][0]
        if not h: print("   ", key, "no Spirit of Hunger"); continue
        r = {}
        e = q("select unit,min(t),max(t),x/100.0,y/100.0 from creature_sample where run_id=? and instance_id=? and unit in (select id from unit where "
              "name='Starvation Effigy') and t between ? and ? group by unit order by 2 limit 1", run, inst, h - 8000, h + 30000)
        if e:
            _, a, b, x, y = e[0]
            d = [math.dist((p, o), (x, y)) for p, o in q("select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t", run, tank, a, b)]
            r["eff_land_yd"] = d[0]; r["eff_min_yd"] = min(d); r["eff_near"] = sum(v <= 10 for v in d) / len(d); r["eff_life"] = (b - a) / 1000
        end = q(f"select max(end_ms) from creature_combat where run_id=? and instance_id=? and unit in {SPIRIT} and abs(begin_x-4120)<4 and abs(begin_y+5124)<4 and "
                "begin_ms between ? and ?", run, inst, h - 15000, h + 100000)[0][0] or h + 125000
        ch = []
        for t, in q("select t from damage_taken where run_id=? and instance_id=? and spell=? and t between ? and ? order by t", run, inst, FEAST, h - 5000, end):
            if not ch or t - ch[-1][1] > 8000: ch.append([t, t])
            ch[-1][1] = t
        r["feasts"] = len(ch); r["_feasts"] = [round((a - h) / 1000) for a, _ in ch]
        s = q("select target in (select id from unit where name='Starvation Effigy'),sum(amount) from damage_done where run_id=? and guid=? and t between ? and ? group by 1", run, sham, h - 5000, h + 30000)
        tot = sum(v for _, v in s); r["sham_eff"] = sum(v for k, v in s if k) / max(tot, 1); r["sham_M"] = tot / 1e6
        held = 0
        for g in gs:
            since = None
            for t, p in q("select t,payload from event where run_id=? and guid=? and type='round' and t between ? and ? order by t", run, g, s0, h + 30000):
                on = SPAWN in p and json.loads(p)["result"].startswith("hold")
                if since is not None and not on: held += min(t - since, 60000); since = None
                elif on and since is None: since = t
        r["held_s"] = held / 1000
        w = q(f"select min(begin_ms) from creature_combat where run_id=? and instance_id=? and unit in {SPIRIT} and abs(begin_x-?)<4 and abs(begin_y-?)<4", run, inst, *SPOT)[0][0]
        r["_woke"] = "asleep" if not w or w > end else f"wakes {(w - s0) / 1000:.0f}s (h0{(w - h) / 1000:+.0f})"
        dead = 0
        for g in gs:
            hp = [x for x, in q("select hp from member_sample where run_id=? and guid=? and t between ? and ? order by t", run, g, s0, s0 + 300000)]
            dead += sum(b == 0 and a > 0 for a, b in zip(hp, hp[1:]))
        r["deaths"] = dead
        r["_plan"] = [json.loads(p)["result"] for p, in q("select payload from event where run_id=? and guid=? and type='chain' and payload like '%stand_planned%' and t between ? and ?", run, tank, h - 15000, h + 5000)]
        out[key] = r
    return out
def p_of(a, b):
    random.seed(1); d = abs(st.mean(a) - st.mean(b)) - 1e-9; al = a + b; n = 0
    for _ in range(20000):
        random.shuffle(al); n += abs(st.mean(al[:len(a)]) - st.mean(al[len(a):])) >= d
    return n / 20000
W = {}
for arg in sys.argv[1:]:
    lab, rest = arg.split("=", 1); db, run = rest.rsplit(":", 1); print("==", lab); W[lab] = wave(db, int(run))
    for k, r in W[lab].items():
        print("  ", k, " ".join(f"{n} {v:.2f}" if isinstance(v, float) else f"{n} {v}" for n, v in r.items() if n[0] != "_"), r["_feasts"], r["_woke"], ",".join(r["_plan"]))
last = list(W)[-1]
for n in ("eff_land_yd", "eff_min_yd", "eff_near", "eff_life", "feasts", "sham_eff", "sham_M", "held_s", "deaths"):
    v = {lab: [r[n] for r in w.values() if n in r] for lab, w in W.items()}
    print(f"{n:12s}", "  ".join(f"{lab} {st.mean(x):.2f}" for lab, x in v.items()), " |", "  ".join(f"p({last}-{lab}) {p_of(v[last], x):.3f}" for lab, x in v.items() if lab != last))

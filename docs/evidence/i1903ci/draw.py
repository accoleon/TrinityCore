#!/usr/bin/env python3
"""The first gather's draw (chain 12 'begin' to 'stand') per +24 party: the walk plan (stand-own legs), the chain rows
(party_approach, stop, regroup, stand), Earthwhisper Tender 241814 casts begun in the draw (time, victim distance) and
their outcome, Earth Bolt 1241214 hits on the tank, the healer's distance to the tank (median over the draw, and at the
stand -1 s), and the tank's ground steps after the stand.
Usage: draw.py DB RUN [SUFFIX...]"""
import json, sqlite3, statistics, sys, math
db, run = sys.argv[1], int(sys.argv[2])
only = set(sys.argv[3:])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = {g: n for g, n in c.execute("select guid,name from bot")}
def pos(g, a, b):
    return [(t, x, y) for t, x, y in c.execute("select t,x,y from event where run_id=? and guid=? and x is not null and t between ? and ? order by t", (run, g, a, b))]
def at(s, t):
    r = min(s, key=lambda r: abs(r[0] - t), default=None)
    return r if r and abs(r[0] - t) < 1500 else None
agg = {"bolt_hits": [], "casts": [], "kicked": [], "heal_d": [], "heal_d_stand": [], "stop": 0, "n": 0, "heal_on_tank": []}
for g, n in sorted(names.items(), key=lambda kv: kv[1]):
    if not n.startswith("Viadok"): continue
    sfx = n[6:]
    if only and sfx not in only: continue
    party = {gg: nn for gg, nn in names.items() if nn.endswith(sfx) and len(nn) - len(sfx) >= 6}
    healer = next((gg for gg, nn in party.items() if nn.startswith("Kukokarn")), None)
    rows = [(t, json.loads(p)) for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type in ('chain','walk_plan','stand') order by t", (run, g))]
    b = next(((t, d) for t, d in rows if d.get('chain') == 12 and d.get('result') == 'begin'), None)
    if not b: continue
    t0, inst = b[0], b[1]['instance_id']
    st = next((t for t, d in rows if d.get('chain') == 12 and d.get('result') == 'stand' and t > t0), None)
    end = st or t0 + 25000
    agg["n"] += 1
    plan = next((d for t, d in rows if t >= t0 and d.get('result') == 'planned'), {})
    ev = []
    for t, d in rows:
        if t0 <= t <= end + 30000 and d.get('result') in ('stop', 'regroup', 'stand', 'collapsed', 'collapse_bound', 'ground_step', 'wipe', 'party_approach', 'stand_clear'):
            if d.get('result') == 'party_approach':
                ev.append(f"{(t-t0)/1000:.1f} approach({d.get('stand_yd',0):.0f})")
            elif d.get('result') == 'ground_step':
                ev.append(f"{(t-t0)/1000:.1f} ground_step(n{d.get('near')}->{d.get('spot_near')},{d.get('step_yd')})")
            else:
                ev.append(f"{(t-t0)/1000:.1f} {d['result']}{'(' + d['why'] + ',' + str(round(d.get('tank_hp_pct',0))) + '%)' if d.get('why') else ''}{'(' + str(round(d.get('tank_hp_pct',0))) + '%)' if d['result']=='stand' else ''}")
    agg["stop"] += any(d.get('result') == 'stop' and t0 <= t <= end for t, d in rows)
    casts = [(t, json.loads(p)) for t, p in c.execute("select t,payload from event where run_id=? and type='enemy_cast_begin' and t between ? and ? and json_extract(payload,'$.instance_id')=? and json_extract(payload,'$.caster_entry')=241814", (run, t0, end, inst))]
    ints = 0
    for gg in party:
        ints += c.execute("select count(*) from event where run_id=? and guid=? and type='interrupt_outcome' and t between ? and ? and json_extract(payload,'$.victim_entry')=241814 and json_extract(payload,'$.result')='interrupted'", (run, gg, t0, end + 3000)).fetchone()[0]
    bolts = c.execute("select count(*), coalesce(sum(json_extract(payload,'$.original')),0) from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ? and json_extract(payload,'$.spell')=1241214", (run, g, t0, end)).fetchone()
    hot = c.execute("select coalesce(sum(json_extract(payload,'$.effective')+coalesce(json_extract(payload,'$.absorbed'),0)),0) from event where run_id=? and guid=? and feature='heal' and type='done' and t between ? and ? and json_extract(payload,'$.target')=?", (run, healer, t0, t0 + 20000, n)).fetchone()[0] if healer else 0
    T, H = pos(g, t0, end), pos(healer, t0, end) if healer else []
    ds = [math.hypot(h[1] - tt[1], h[2] - tt[2]) for h in H for tt in [at(T, h[0])] if tt]
    dst = None
    if st:
        a1, b1 = at(T, st - 1000), at(H, st - 1000)
        if a1 and b1: dst = math.hypot(a1[1] - b1[1], a1[2] - b1[2])
    agg["bolt_hits"].append(bolts[0]); agg["casts"].append(len(casts)); agg["kicked"].append(ints); agg["heal_on_tank"].append(hot)
    if ds: agg["heal_d"].append(statistics.median(ds))
    if dst is not None: agg["heal_d_stand"].append(dst)
    print(f"{sfx}: stand_own {plan.get('stand_own')} order {plan.get('order')}; stand {'%.1f s' % ((st - t0) / 1000) if st else 'none'}")
    print(f"   rows {', '.join(ev)}")
    print(f"   Tender casts in the draw {[(round((t - t0) / 1000, 1), round(d['victim_yd'])) for t, d in casts]}, interrupted {ints}; Earth Bolt on the tank {bolts[0]} hits {bolts[1] / 1e3:.0f}k; "
          f"healer on the tank 0-20 s {hot / 1e3:.0f}k; healer-tank median {statistics.median(ds) if ds else float('nan'):.0f} yd, at stand -1 s {dst if dst is None else round(dst)}")
m = lambda v: statistics.median(v) if v else float('nan')
print(f"\n{agg['n']} parties: tank_health/timeout stops {agg['stop']}; Tender casts in the draw median {m(agg['casts'])} (sum {sum(agg['casts'])}, interrupted {sum(agg['kicked'])}); "
      f"Earth Bolt hits on the tank median {m(agg['bolt_hits'])} (mean {sum(agg['bolt_hits'])/max(1,len(agg['bolt_hits'])):.1f}); healer-tank median {m(agg['heal_d']):.0f} yd, at stand -1 s {m(agg['heal_d_stand']):.0f} yd; "
      f"healer on the tank 0-20 s median {m(agg['heal_on_tank'])/1e3:.0f}k")

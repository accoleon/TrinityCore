#!/usr/bin/env python3
"""Item 1283: per finder party in a bots-events window, every pull of the Shadowy Attendant 47231 pack under Baron
Silverlaine: the hold_spot rows (kept_boss and its `then`), the tank's out_of_melee summary rows on Attendants (closes,
out_s), its max threat per Attendant (Combat.spacing.posture what=melee rows), its damage on Attendants, its
move_refused rows by kind (sum of `refused`), its melee_gate rows, deaths in the pull (killer) and wipe rows.
usage: attendant.py <bots-events.sqlite> <t0 ms> [group-substring ...]"""
import json, sqlite3, sys
from collections import defaultdict

db, t0 = sys.argv[1], int(sys.argv[2])
only = sys.argv[3:]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = dict(c.execute("select guid, name from bot"))
s = lambda t: (t - t0) / 1000.0
rows = lambda sql, *a: c.execute(sql, a).fetchall()

groups = defaultdict(set)
for guid, g in rows("select guid, json_extract(payload,'$.group') from event where t >= ? and feature='run' and type='enter' and map=33", t0):
    if guid is not None and g:
        groups[g].add(guid)
pooled = defaultdict(float)
for g in sorted(groups):
    if only and not any(o in g for o in only):
        continue
    members = sorted(groups[g])
    ml = ",".join(map(str, members))
    pulls = rows("select t, guid, payload from event where t >= ? and feature='pull' and type='pull' and json_extract(payload,'$.group')=? order by t", t0, g)
    if not pulls:
        continue
    tank = pulls[0][1]
    cls = dict(rows(f"select guid, class from bot where guid in ({ml})"))
    print(f"== {g} tank {names.get(tank)} ({tank}) members " + ",".join(f"{names.get(m)}({m},class {cls.get(m)})" for m in members))
    for t, guid, p in pulls:
        d = json.loads(p)
        if d.get('entry') != 47231:
            continue
        n = d['pull_n']
        nxt = rows("select min(t) from event where t > ? and feature='pull' and type='pull' and json_extract(payload,'$.group')=?", t, g)[0][0]
        end = min(x for x in (nxt, t + 180000) if x)
        tdie = rows("select min(t) from event where guid=? and t between ? and ? and type='died' and feature='death'", tank, t, end)[0][0]
        tend = tdie or end   # the tank's rows stop at its death
        pooled['pulls'] += 1
        print(f"  pull_n {n} at {s(t):.1f}s picker {d.get('picker')} pack {d.get('pack')} target_yd {d.get('target_yd', 0):.1f}; window to {s(end):.1f}s")
        kept = 0
        for tt, p2 in rows("select t, payload from event where guid=? and t between ? and ? and feature='pull' and type='hold_spot'", tank, t - 100, end):
            h = json.loads(p2)
            kept += h.get('result') == 'kept_boss'
            print(f"    hold_spot {s(tt):.1f}s result={h.get('result')} then={h.get('then', '')} target={h.get('target', '')} tank_yd={h.get('tank_yd', h.get('spot_yd', ''))} boss_yd={h.get('boss_yd', '')} held_ms={h.get('held_ms', '')}")
        pooled['kept_boss_pulls'] += kept > 0
        closes = 0; out_s = 0.0
        for tt, p2 in rows("select t, payload from event where guid=? and t between ? and ? and type='out_of_melee' and json_extract(payload,'$.what')='summary' and json_extract(payload,'$.enemy')='Shadowy Attendant'", tank, t, tend):
            h = json.loads(p2)
            closes += h.get('closes') or 0
            out_s += h.get('out_s') or 0.0
        thr = defaultdict(float)
        for tt, p2 in rows("select t, payload from event where guid=? and t between ? and ? and feature='spacing' and type='posture' and json_extract(payload,'$.what')='melee' and json_extract(payload,'$.entry')=47231", tank, t, tend):
            h = json.loads(p2)
            thr['n'] += 1
            thr['max'] = max(thr['max'], float(h.get('threat') or 0))
        melee_rows = int(thr['n'])
        dmg = rows("select count(distinct json_extract(payload,'$.target_guid')), coalesce(sum(json_extract(payload,'$.amount')),0) from event where guid=? and t between ? and ? and feature='damage' and type='done' and json_extract(payload,'$.target_entry')=47231", tank, t, tend)[0]
        ref = rows("select json_extract(payload,'$.kind'), count(*), sum(json_extract(payload,'$.refused')), group_concat(distinct json_extract(payload,'$.nearest_name')) from event where guid=? and t between ? and ? and type='move_refused' group by 1", tank, t, tend)
        gate = rows("select json_extract(payload,'$.what'), json_extract(payload,'$.why'), count(*), min(json_extract(payload,'$.bot_yd3d')) from event where guid=? and t between ? and ? and type='melee_gate' group by 1,2", tank, t, tend)
        print(f"    tank Attendant out_of_melee: closes {closes} out_s {out_s:.1f}; posture melee rows on Attendants {melee_rows} max threat {thr['max']:.0f}; damage on {dmg[0]} Attendants {dmg[1]}")
        print("    tank move_refused by kind (rows, refused sum, nearest): " + ("; ".join(f"{k} {a} {b} [{nn}]" for k, a, b, nn in ref) or "none"))
        print("    tank melee_gate (what/why rows min bot_yd3d): " + ("; ".join(f"{a}/{b} {k} {m}" for a, b, k, m in gate) or "none"))
        pooled['closes'] += closes
        pooled['reached_or_threat'] += (closes > 0 or melee_rows > 0 or dmg[1] > 0)
        pooled['chase_refused'] += sum(b or 0 for k, a, b, nn in ref if k == 'chase')
        deaths = rows(f"select t, guid, payload from event where t between ? and ? and type='died' and feature='death' and guid in ({ml}) order by t", t, end)
        for tt, guid, p2 in deaths:
            h = json.loads(p2)
            print(f"    death {s(tt):.1f}s {names.get(guid)} killer {h.get('killer_name')} {h.get('killer_entry')}")
            pooled['deaths'] += 1
            pooled['deaths_47231'] += h.get('killer_entry') == 47231
        wipes = rows("select t, json_extract(payload,'$.result') from event where t between ? and ? and feature='wipe' and type='wipe' and json_extract(payload,'$.group')=?", t, end, g)
        for tt, r in wipes:
            print(f"    wipe {s(tt):.1f}s result={r}")
            pooled['wipes'] += r == 'detected'
    allw = rows("select count(*) from event where t >= ? and feature='wipe' and type='wipe' and json_extract(payload,'$.result')='detected' and json_extract(payload,'$.group')=?", t0, g)[0][0]
    print(f"  party wipes (result=detected, whole window): {allw}")
print("pooled:", {k: (int(v) if float(v).is_integer() else v) for k, v in pooled.items()})

#!/usr/bin/env python3
"""Item 1162 run 3 readout (read-only): readout-run3.py <bots-events.sqlite> <run_id> [minutes]

Per finder party whose run.enter start row is in <run_id>, within [run enter, run enter + minutes (default 40)]:
members (and the ones whose role set was deferred for `stunned` at entry, with the minute each first stands more than
2 yd from its entry spot), the five Shadowfang Keep boss kills (minute), deaths (Combat.death.died on map 33), wipes
(Group.wipe.wipe detected), Travel.door.cut holds (item 1160 holds.py rule: one member's cuts on one door spawn with gaps
<= 10 s form a cluster; the hold runs from its first cut to the member's next row more than 2 yd from the last cut's
spot) over 10 s, split by the mover's motion when cut (8 point = guide walk when the member's last Travel.steer.leg
caller is dungeon_guide / dungeon_guide_path, 5 chase, 14 follow, 0 idle, other); a motion-8 cut is marked `probe` when
its destination is not the destination of the member's last steer leg (a PathGenerator probe, not its walk), and a
motion-0 cut is always a probe (the mover stands). Cell Door 224816 holds,
Guide.step.point_z of each order's own point (waypoint -1), path waypoints reached / skipped / points per order, and the
distinct creatures dealing damage to the party per pull window (Group.pull.pull result=pulling to the next one) before
Baron Ashbury dies.
"""
import collections, json, sqlite3, sys

BOSSES = ['Baron Ashbury', 'Baron Silverlaine', 'Commander Springvale', 'Lord Walden', 'Lord Godfrey']
db, run = sys.argv[1], int(sys.argv[2])
window = float(sys.argv[3]) * 60000 if len(sys.argv) > 3 else 40 * 60000
c = sqlite3.connect('file:' + db + '?mode=ro', uri=True)
q = lambda s, a=(): c.execute(s, a).fetchall()
J = lambda k: f"json_extract(payload,'$.{k}')"
pooled_att, pooled_holds = [], []
for (g,) in q(f"select distinct {J('group')} from event where run_id=? and feature='run' and type='enter' and {J('what')}='start' order by t", (run,)):
    t0 = q(f"select min(t) from event where run_id=? and feature='run' and type='enter' and {J('group')}=?", (run, g))[0][0]
    t1 = t0 + window
    mem = [r[0] for r in q(f"select distinct guid from event where run_id=? and feature='run' and type='enter' and {J('what')}='member' and {J('group')}=?", (run, g))]
    ml = ','.join(map(str, mem))
    names = dict(q(f"select guid, name from bot where guid in ({ml})"))
    fac = q(f"select {J('faction')} from event where run_id=? and feature='run' and type='enter' and {J('what')}='guide' and {J('group')}=?", (run, g))
    mins = lambda t: round((t - t0) / 60000.0, 1)
    print(f"== {g} faction {fac[0][0] if fac else '?'} (1 Alliance, 2 Horde) members {', '.join(f'{names.get(m, m)} {m}' for m in mem)}")
    # stunned at entry
    st = q(f"select distinct guid from event where run_id=? and guid in ({ml}) and feature='gear' and type='role_set_deferred' and {J('why')}='stunned' and t between ? and ?", (run, t0 - 60000, t0 + 60000))
    for (gu,) in st:
        p0 = q("select x, y from event where guid=? and t>=? and map=33 and x is not null order by t limit 1", (gu, t0))
        mv = q("select min(t) from event where guid=? and t>=? and t<=? and map=33 and ((x-?)*(x-?)+(y-?)*(y-?))>4", (gu, t0, t1, p0[0][0], p0[0][0], p0[0][1], p0[0][1])) if p0 else [(None,)]
        dd = q("select min(t) from event where guid=? and t>=? and t<=? and feature='death' and type='died'", (gu, t0, t1))[0][0]
        print(f"   stunned at entry: {names.get(gu, gu)} {gu}; first more than 2 yd from its entry spot at minute "
              f"{mins(mv[0][0]) if mv[0][0] else 'never'}; first death at minute {mins(dd) if dd else 'none'}")
    kills = {r[0]: mins(r[1]) for r in q(f"select {J('name')}, min(t) from event where run_id=? and t between ? and ? and feature='pull' and type='kill' and {J('group')}=? group by 1", (run, t0, t1, g)) if r[0] in BOSSES}
    print("   bosses: " + '; '.join(f"{b} {kills.get(b, '-')}" for b in BOSSES) + f"; all five: {'yes' if all(b in kills for b in BOSSES) else 'no'}")
    deaths = q(f"select count(*) from event where run_id=? and t between ? and ? and feature='death' and type='died' and map=33 and guid in ({ml})", (run, t0, t1))[0][0]
    killers = collections.Counter(r[0] for r in q(f"select {J('killer_name')} from event where run_id=? and t between ? and ? and feature='death' and type='died' and map=33 and guid in ({ml})", (run, t0, t1)))
    wipes = q(f"select count(*) from event where run_id=? and t between ? and ? and feature='wipe' and type='wipe' and {J('result')}='detected' and {J('group')}=?", (run, t0, t1, g))[0][0]
    print(f"   deaths {deaths} {dict(killers)}; wipes {wipes}")
    # door holds
    rows = q(f"select guid, {J('door_spawn')}, t, {J('motion')}, {J('dst_x')}, {J('dst_y')}, {J('dst_z')} from event where run_id=? and t between ? and ? and feature='door' and type='cut' and guid in ({ml}) order by guid, 2, t", (run, t0, t1))
    spans, cur = [], None
    for gu, d, t, m, dx, dy, dz in rows:
        leg = q(f"select {J('caller')}, {J('dst_x')}, {J('dst_y')}, {J('dst_z')} from event where guid=? and t<=? and t>=? and feature='steer' and type='leg' order by t desc limit 1", (gu, t, t - 60000))
        caller = leg[0][0] if leg else None
        probe = not leg or abs(leg[0][1] - dx) > 1 or abs(leg[0][2] - dy) > 1 or abs(leg[0][3] - dz) > 3
        if m == 8:
            kind = 'guide walk' if caller in ('dungeon_guide', 'dungeon_guide_path') else f'point ({caller})'
        else:
            kind = {5: 'chase', 14: 'follow'}.get(m, f'other (motion {m})')
        if m == 0:
            kind = 'idle (a path probe: the mover stands)'
        elif m == 8 and probe:
            kind += ' probe'
        if cur and cur['g'] == gu and cur['d'] == d and t - cur['b'] <= 10000:
            cur['b'] = t; cur['n'] += 1; cur['k'][kind] += 1; cur['dst'].add((round(dx, 1), round(dy, 1), round(dz, 1)))
        else:
            if cur: spans.append(cur)
            cur = dict(g=gu, d=d, a=t, b=t, n=1, k=collections.Counter({kind: 1}), dst={(round(dx, 1), round(dy, 1), round(dz, 1))})
    if cur: spans.append(cur)
    for s in spans:
        p = q("select x, y from event where guid=? and t=? and x is not null limit 1", (s['g'], s['b']))
        nx = q("select t from event where guid=? and t>? and t<=? and map=33 and ((x-?)*(x-?)+(y-?)*(y-?))>4 order by t limit 1", (s['g'], s['b'], t1, p[0][0], p[0][0], p[0][1], p[0][1])) if p else []
        s['h'] = ((nx[0][0] if nx else min(t1, q("select max(t) from event where run_id=?", (run,))[0][0])) - s['a']) / 1000.0
        s['open'] = not nx
    big = sorted([s for s in spans if s['h'] > 10], key=lambda s: -s['h'])
    split = collections.Counter(s['k'].most_common(1)[0][0] for s in big)
    pooled_holds += big
    print(f"   door.cut clusters {len(spans)}; holds over 10 s {len(big)}; by kind {dict(split)}")
    for s in big:
        print(f"      door {s['d']} {names.get(s['g'], s['g'])} minute {mins(s['a'])}: {s['h']:.1f} s{' (to the window end)' if s['open'] else ''}, "
              f"cuts {s['n']}, kinds {dict(s['k'])}, dst {sorted(s['dst'])[:3]}")
    cell = [round(s['h'], 1) for s in spans if s['d'] == 224816]
    print(f"   Cell Door 224816 holds {len(cell)}: {cell}")
    pz = q(f"select {J('step')}, round({J('z')},2), {J('rule')}, coalesce(nullif({J('npc_name')},''),'-') from event where run_id=? and t between ? and ? and feature='step' and type='point_z' and {J('group')}=? and {J('waypoint')}=-1 group by {J('step')} order by {J('step')}", (run, t0, t1, g))
    print("   point_z (order z rule npc): " + '; '.join(f"{o} {z} {r}{'' if n == '-' else ' ' + n}" for o, z, r, n in pz))
    wp = q(f"select {J('step')}, sum(type='path_waypoint'), sum(type='path_waypoint_skipped'), max({J('points')}) from event where run_id=? and t between ? and ? and feature='steer' and type like 'path_waypoint%' and {J('group')}=? group by 1 order by 1", (run, t0, t1, g))
    print("   waypoints (order reached/skipped/points): " + '  '.join(f"{o} {a}/{b}/{n}" for o, a, b, n in wp))
    # attackers per pull window before Ashbury
    ash = q(f"select min(t) from event where run_id=? and t between ? and ? and feature='pull' and type='kill' and {J('group')}=? and {J('name')}='Baron Ashbury'", (run, t0, t1, g))[0][0] or t1
    pulls = [r[0] for r in q(f"select t from event where run_id=? and t between ? and ? and feature='pull' and type='pull' and {J('result')}='pulling' and {J('group')}=? order by t", (run, t0, ash, g))]
    edges = [t0] + pulls + [ash]
    att = []
    for a, b in zip(edges, edges[1:]):
        att.append(q(f"select count(distinct {J('source_guid')}) from event where t>=? and t<? and feature='damage' and type='taken' and guid in ({ml}) and {J('source_guid')} like 'Creature%'", (a, b))[0][0])
    srt = sorted(att)
    pooled_att += att if kills.get('Baron Ashbury') is not None else []
    print(f"   attackers per pull window to {'the Ashbury kill' if 'Baron Ashbury' in kills else 'the window end (no Ashbury kill)'}: {att} "
          f"median {srt[len(srt)//2] if srt else '-'} worst {max(att) if att else '-'}")
srt = sorted(pooled_att)
print(f"pooled attackers per pull window (parties that killed Ashbury): n {len(srt)} median {srt[len(srt)//2] if srt else '-'} worst {max(srt) if srt else '-'}")
print(f"pooled holds over 10 s: {len(pooled_holds)} by kind {dict(collections.Counter(s['k'].most_common(1)[0][0] for s in pooled_holds))}")

#!/usr/bin/env python3
"""Raid damage per 10 s window of a Twin Fangs pull (events sqlite, Combat.damage.done of the pull's players) beside the
reference's (Warcraft Logs DamageDone table per window, ref-*.json), and per window: the dps players' damage share
active (a damage row in the second), yards moved (event positions), hazard escape orders (Combat.avoid.hazard) by source,
and the boss casts of the pull's instance (Server.log `[3421 t=...] ... casts`).
usage: windows.py SQLITE SERVERLOG REF.json ENC [ENC...]"""
import sys, json, sqlite3, re, math, collections
db, slog, refp, encs = sys.argv[1], sys.argv[2], sys.argv[3], [int(x) for x in sys.argv[4:]]
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
ref = json.load(open(refp))
refw = {int(w['t0'] // 10): w['kps'] for w in ref['windows']}
lines = open(slog, errors='replace').read().splitlines()
W = 10
for enc in encs:
    inst, opened, ended = c.execute('select instance_id, opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone()
    players = {g: (n, r) for g, n, r in c.execute('select guid,name,role from encounter_player where encounter=?', (enc,))}
    dps = {g for g, (n, r) in players.items() if r not in ('tank', 'healer')}
    nw = int(math.ceil((ended - opened) / 1000 / W))
    dmg = [0.0] * nw
    active = [set() for _ in range(nw)]
    for g, t, p in c.execute("select guid,t,payload from event where feature='damage' and type='done' and t between ? and ?", (opened, ended)):
        if g not in players: continue
        i = min(int((t - opened) / 1000 // W), nw - 1)
        dmg[i] += json.loads(p).get('amount', 0)
        if g in dps: active[i].add((g, int((t - opened) / 1000)))
    move = [0.0] * nw
    last = {}
    for g, t, x, y in c.execute("select guid,t,x,y from event where t between ? and ? and x is not null order by guid,t", (opened, ended)):
        if g not in dps: continue
        if g in last:
            d = math.hypot(x - last[g][0], y - last[g][1])
            if d < 40: move[min(int((t - opened) / 1000 // W), nw - 1)] += d
        last[g] = (x, y)
    haz = [collections.Counter() for _ in range(nw)]
    for g, t, p in c.execute("select guid,t,payload from event where feature='avoid' and type='hazard' and t between ? and ?", (opened, ended)):
        if g not in players: continue
        q = json.loads(p)
        if q.get('what') in ('clear',): continue
        haz[min(int((t - opened) / 1000 // W), nw - 1)][(q.get('what'), q.get('source'))] += 1
    casts = [collections.Counter() for _ in range(nw)]
    rx = re.compile(r'\[3421 t=([0-9.]+)s i%d\] (\S+) \(\d+\) (?:casts \d+ ([^-]+?)(?: on | -|$)|stage (.*))' % inst)
    for l in lines:
        m = rx.search(l)
        if not m: continue
        i = min(int(float(m.group(1)) // W), nw - 1)
        casts[i][m.group(3).strip() if m.group(3) else 'stage ' + m.group(4)] += 1
    ndps = len(dps)
    print('== encounter %d instance %d: %.1f s, %d dps players, raid %.0f k/s (ref %s %.0f k/s)' % (
        enc, inst, (ended - opened) / 1000, ndps, sum(dmg) / ((ended - opened) / 1000) / 1000, ref['code'], ref['duration_s'] and sum(w['damage'] for w in ref['windows']) / ref['duration_s'] / 1000))
    print('%-8s %7s %7s %5s %6s %7s  %-40s %s' % ('window', 'ours', 'ref', 'ratio', 'act%', 'yd/dps', 'hazard orders (what:source n)', 'boss casts'))
    for i in range(nw):
        span = min(W, (ended - opened) / 1000 - i * W)
        k = dmg[i] / span / 1000
        r = refw.get(i)
        hz = ', '.join('%s:%s %d' % (a, b, n) for (a, b), n in haz[i].most_common(4))
        cs = ', '.join('%s %d' % (a, n) for a, n in casts[i].most_common(5) if a not in ('Ravenous Feast', 'Feasted'))
        print('%3d-%-4d %7.0f %7s %5s %5.0f%% %7.1f  %-40s %s' % (i * W, i * W + span, k, '%.0f' % r if r else '-', '%.2f' % (k / r) if r else '-',
            100.0 * len(active[i]) / (ndps * span), move[i] / ndps, hz[:40], cs[:120]))

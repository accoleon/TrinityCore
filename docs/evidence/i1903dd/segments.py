"""Where a +24 party's time goes: each party's seconds from the key start to a route pull (default 12) and to 30 min, in
1 s bins, as fighting / drawing / walking / waiting (by cause), from a bots-events database.

usage: segments.py DB RUN [--to-route N] [--end S]

Bins, first match wins:
  fight  - a member deals damage (Combat.damage.done) in the bin, or the tank takes damage while a member dealt
           damage within 3 s
  draw   - the tank takes or deals damage with no other member dealing any, or the bin lies between a
           Group.pull.pull pulling / Group.pull.chain draw row and the next fight bin (at most 30 s)
  walk   - the tank moved 1.5 yd or more in the bin (positions of every tank event carrying x, y)
  wait:* - otherwise; the cause is the open window of: healer_hold (held -> ready), regroup (holding -> gathered),
           gate (a Group.gate.use within the last 6 s: the click and its channel), patrol (a Group.pull.patrol row
           within 15 s), pull_held (Group.pull.pull held), after_gate_failed (after Group.gate.failed), else other
"""
import sqlite3, sys, json, collections, math, statistics

db, run = sys.argv[1], int(sys.argv[2])
to_route = 12
end_s = 1800
a = sys.argv[3:]
if '--to-route' in a: to_route = int(a[a.index('--to-route') + 1])
if '--end' in a: end_s = int(a[a.index('--end') + 1])
c = sqlite3.connect(db)

parties = {}
for name, t, payload in c.execute(
        "select b.name, e.t, e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and e.feature='run' "
        "and e.type='keystone' and json_extract(e.payload,'$.result')='running'", (run,)):
    p = json.loads(payload)
    key = p.get('level')
    sfx = name[-2:]
    if sfx not in parties or t < parties[sfx]['t0']:
        parties[sfx] = {'t0': t, 'key': key}

def members(sfx):
    return [(g, n) for g, n in c.execute("select guid, name from bot where name like ?", ('%' + sfx,))]

out = []
gates = {}
for sfx in sorted(parties):
    P = parties[sfx]; t0 = P['t0']
    mem = members(sfx)
    guids = [g for g, _ in mem]
    q = ','.join(str(g) for g in guids)
    # tank: the member that is the controller's tank (Brewmaster); found by the capacity rows' members role 't'
    tank = None
    for g, n in mem:
        if n.startswith('Viadok'):
            tank = g
    if tank is None:
        continue
    # route pull starts
    rp = {}
    for t, payload in c.execute(f"select t, payload from event where run_id=? and guid in ({q}) and feature='pull' and type='route_pull' order by t", (run,)):
        p = json.loads(payload)
        n = p.get('route_pull') or p.get('pull') or p.get('n')
        if n is None: continue
        n = int(float(n))
        rp.setdefault(n, (t - t0) / 1000)
    horizon = end_s
    nb = horizon
    fight_any = [False] * nb; tank_dmg = [False] * nb; mem_dmg = [False] * nb
    for g, t in c.execute(f"select guid, t from event where run_id=? and guid in ({q}) and feature='damage' and type in ('done','white') and t>=? and t<?", (run, t0, t0 + nb * 1000)):
        b = (t - t0) // 1000
        if g == tank: tank_dmg[b] = True
        else: mem_dmg[b] = True
    tank_hit = [False] * nb
    for (t,) in c.execute("select t from event where run_id=? and guid=? and feature='damage' and type='taken' and t>=? and t<?", (run, tank, t0, t0 + nb * 1000)):
        tank_hit[(t - t0) // 1000] = True
    for b in range(nb):
        near = any(mem_dmg[max(0, b - 3):b + 1])
        fight_any[b] = mem_dmg[b] or (tank_hit[b] and near) or (tank_dmg[b] and near)
    # tank movement
    pos = collections.defaultdict(list)
    for t, x, y in c.execute("select t, x, y from event where run_id=? and guid=? and x is not null and t>=? and t<?", (run, tank, t0, t0 + nb * 1000)):
        pos[(t - t0) // 1000].append((x, y))
    moved = [False] * nb
    last = None
    for b in range(nb):
        if pos[b]:
            first = pos[b][0]; lastp = pos[b][-1]
            ref = last if last else first
            d = math.hypot(lastp[0] - ref[0], lastp[1] - ref[1])
            moved[b] = d >= 1.5
            last = lastp
    # windows
    rows = list(c.execute(f"select t, feature, type, payload from event where run_id=? and guid in ({q}) and subsystem='Group' and t>=? and t<? order by t", (run, t0, t0 + nb * 1000)))
    draw_start = []; hh = []; rg = []; gate_use = []; patrol = []; held = []; gate_failed = None
    hh_open = rg_open = None
    for t, f, ty, payload in rows:
        b = (t - t0) // 1000
        p = json.loads(payload); r = p.get('result')
        if (f == 'pull' and ty == 'pull' and r == 'pulling') or (f == 'pull' and ty == 'chain' and r == 'draw'):
            draw_start.append(b)
        elif f == 'pull' and ty == 'healer_hold':
            if r == 'held': hh_open = b
            elif r == 'ready' and hh_open is not None: hh.append((hh_open, b)); hh_open = None
        elif f == 'lead' and ty == 'regroup':
            if r == 'holding' and rg_open is None: rg_open = b
            elif r in ('gathered', 'gave_up') and rg_open is not None: rg.append((rg_open, b)); rg_open = None
        elif f == 'gate' and ty == 'use': gate_use.append(b)
        elif f == 'gate' and ty == 'failed' and gate_failed is None: gate_failed = b
        elif f == 'pull' and ty == 'patrol': patrol.append(b)
        elif f == 'pull' and ty == 'pull' and r == 'held': held.append(b)
    drawing = [False] * nb
    for s in draw_start:
        for b in range(s, min(nb, s + 30)):
            if fight_any[b]: break
            drawing[b] = True
    def inwin(b, wins): return any(s <= b <= e for s, e in wins)
    cls = []
    for b in range(nb):
        if fight_any[b]: k = 'fight'
        elif drawing[b] or tank_hit[b] or tank_dmg[b]: k = 'draw'
        elif moved[b]: k = 'walk'
        elif inwin(b, hh): k = 'wait:healer_hold'
        elif inwin(b, rg): k = 'wait:regroup'
        elif any(0 <= b - g <= 6 for g in gate_use): k = 'wait:gate_use'
        elif any(0 <= b - g <= 15 for g in patrol): k = 'wait:patrol'
        elif gate_failed is not None and b >= gate_failed: k = 'wait:after_gate_failed'
        elif any(0 <= b - h <= 15 for h in held): k = 'wait:pull_held'
        else: k = 'wait:other'
        cls.append(k)
    rp12 = rp.get(to_route)
    # the gate and The Hoardmonger
    g = {'picks': 0, 'uses': 0, 'stalled': 0, 'first_use': None, 'done': None, 'failed': None, 'boss': None}
    for t, ty, payload in c.execute(f"select t, type, payload from event where run_id=? and guid in ({q}) and feature='gate' and t>=? order by t", (run, t0)):
        p = json.loads(payload); s_ = round((t - t0) / 1000)
        if ty == 'pick': g['picks'] += 1
        elif ty == 'use' and p.get('result') == 'used':
            g['uses'] += 1; g['first_use'] = g['first_use'] if g['first_use'] is not None else s_
        elif ty == 'use': g['stalled'] += 1
        elif ty == 'done' and g['done'] is None: g['done'] = s_
        elif ty == 'failed' and g['failed'] is None: g['failed'] = s_ if p.get('reason') != 'timeout' else f"{s_} timeout"
    for (t,) in c.execute(f"select min(t) from event where run_id=? and guid in ({q}) and feature='pull' and type='engaged' and json_extract(payload,'$.entry')=241812 and t>=?", (run, t0)):
        g['boss'] = round((t - t0) / 1000) if t else None
    gates[sfx] = g
    out.append((sfx, P['key'], rp, rp12, cls, gate_failed))

kinds = ['fight', 'draw', 'walk', 'wait:healer_hold', 'wait:regroup', 'wait:gate_use', 'wait:patrol', 'wait:pull_held', 'wait:after_gate_failed', 'wait:other']
for label, cut in (('key start to route pull %d' % to_route, 'rp'), ('route pull %d to The Hoardmonger engaged' % to_route, 'gate'), ('key start to %d s' % end_s, 'end')):
    print(f'\n## {label} (seconds per party)\n')
    print('| party | key | span s | ' + ' | '.join(kinds) + ' |')
    print('|---|---|---|' + '---|' * len(kinds))
    tot = collections.defaultdict(list)
    for sfx, key, rp, rp12, cls, gf in out:
        lo = 0
        span = int(rp12) if cut == 'rp' and rp12 is not None else (len(cls) if cut == 'end' else None)
        if cut == 'gate':
            boss = gates[sfx]['boss']
            span = None
            if rp12 is not None and boss is not None:
                lo, span = int(rp12), int(boss) - int(rp12)
        if span is None:
            print(f'| {sfx} | {key} | - |' + ' - |' * len(kinds)); continue
        cnt = collections.Counter(cls[lo:lo + span])
        if key == 24:
            for k in kinds: tot[k].append(cnt.get(k, 0))
            tot['span'].append(span)
        print(f'| {sfx} | {key} | {span} | ' + ' | '.join(str(cnt.get(k, 0)) for k in kinds) + ' |')
    if tot['span']:
        print(f'| +24 median | 24 | {statistics.median(tot["span"]):.0f} | ' + ' | '.join(f'{statistics.median(tot[k]):.0f}' for k in kinds) + ' |')

print('\n## Route pull starts (s from key start)\n')
allrp = sorted({n for _, _, rp, _, _, _ in out for n in rp})
print('| party | key | ' + ' | '.join(str(n) for n in allrp) + ' | gate failed |')
print('|---|---|' + '---|' * (len(allrp) + 1))
med = collections.defaultdict(list)
for sfx, key, rp, _, _, gf in out:
    print(f'| {sfx} | {key} | ' + ' | '.join(f'{rp[n]:.0f}' if n in rp else '-' for n in allrp) + f' | {gf if gf is not None else "-"} |')
    if key == 24:
        for n in rp: med[n].append(rp[n])
print('| +24 median (parties reaching) | 24 | ' + ' | '.join(f'{statistics.median(med[n]):.0f} ({len(med[n])})' if med[n] else '-' for n in allrp) + ' | |')

print('\n## The offering gate and The Hoardmonger (s from key start)\n')
print('| party | key | route pull %d | gate first use | uses | spawns given up (stalled) | gate done | gate failed | Hoardmonger engaged | route pull %d -> engaged s |' % (to_route, to_route))
print('|---|---|---|---|---|---|---|---|---|---|')
for sfx, key, rp, rp12, cls, gf in out:
    g = gates[sfx]
    d = (g['boss'] - rp12) if (g['boss'] is not None and rp12 is not None) else '-'
    f = lambda v: '-' if v is None else (f'{v:.0f}' if isinstance(v, float) else str(v))
    print(f"| {sfx} | {key} | {f(rp12)} | {f(g['first_use'])} | {g['uses']} | {g['stalled']} | {f(g['done'])} | {f(g['failed'])} | {f(g['boss'])} | {d if d == '-' else round(d)} |")

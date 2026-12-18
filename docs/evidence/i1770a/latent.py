#!/usr/bin/env python3
"""Latent Cultist (1288554) hits per Nek'zali pull, one row per hit with its context.

usage: latent.py SQLITE SERVER_LOG [--enc ID,...] [--rows]
Per hit: pull time, victim, role (spec role; queued role beside it), victim position and distance from the well
(Nek'zali's home 205.8,-0.2), the areatrigger whose aura it is (last `casts 1288554 ... on <victim> - areatrigger N`
line of that instance), the nearest spirit (orbit model from the `walks round the well` lines: clockwise at the logged
speed on the logged circle), the victim's target (last Combat.encounter.stand target), the tanks' positions and the
victim's last movement event (owner claim / encounter move / hazard avoid / stand walk) in the 3 s before the hit.
"""
import json, math, re, sqlite3, sys
from collections import defaultdict

WELL = (205.824, -0.182)
args = sys.argv[1:]
db, log = args[0], args[1]
encs = None
if '--enc' in args:
    encs = [int(x) for x in args[args.index('--enc') + 1].split(',')]
rows_out = '--rows' in args

con = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
con.row_factory = sqlite3.Row
pulls = con.execute("select * from encounter where encounter_id=3470 and result='kill' order by id").fetchall()
if encs:
    pulls = [p for p in pulls if p['id'] in encs]

LINE = re.compile(r'\[3470 t=([0-9.]+)s i(\d+)\] (.*)')
casts = defaultdict(list)   # (inst, victim) -> [(t, at)]
walks = defaultdict(list)   # inst -> [(t, guid, x, y, r, speed)]
steps = defaultdict(list)
names_by_inst = defaultdict(set)
for line in open(log, errors='replace'):
    m = LINE.search(line)
    if not m:
        continue
    t, inst, rest = float(m.group(1)), int(m.group(2)), m.group(3)
    c = re.search(r'casts 1288554 Latent Cultist on (\S+) - areatrigger (\d+)', rest)
    if c:
        casts[(inst, c.group(1))].append((t, int(c.group(2))))
        names_by_inst[inst].add(c.group(1))
    w = re.search(r'Latent Cultist (\S+) walks round the well at \(([-0-9.]+), ([-0-9.]+)\): ([0-9.]+) yd out, ([0-9.]+) yd/s', rest)
    if w:
        walks[inst].append((t, w.group(1), float(w.group(2)), float(w.group(3)), float(w.group(4)), float(w.group(5))))
    if 'Entwined Step' in rest:
        steps[inst].append(t)

def spirit_positions(inst, t):
    last = {}
    for (wt, g, x, y, r, sp) in walks[inst]:
        if wt <= t:
            last[g] = (wt, x, y, r, sp)
    out = []
    for g, (wt, x, y, r, sp) in last.items():
        a0 = math.atan2(y - WELL[1], x - WELL[0])
        a = a0 - sp / r * (t - wt)
        out.append((WELL[0] + r * math.cos(a), WELL[1] + r * math.sin(a), r))
    return out

def last_event(guid, t, kinds, window_ms=3000):
    q = ("select subsystem||'.'||feature||'.'||type k, t, payload from event where guid=? and t between ? and ? and ("
         + ' or '.join("(subsystem=? and feature=? and type=?)" for _ in kinds) + ") order by t desc limit 1")
    params = [guid, t - window_ms, t]
    for k in kinds:
        params += k.split('.')
    return con.execute(q, params).fetchone()

def last_pos(guid, t):
    r = con.execute("select x,y from event where guid=? and t between ? and ? and x is not null order by t desc limit 1",
                    (guid, t - 2000, t)).fetchone()
    return (r['x'], r['y']) if r else None

summary = []
for p in pulls:
    players = {r['guid']: r for r in con.execute('select * from encounter_player where encounter=?', (p['id'],))}
    names = {r['name'] for r in players.values()}
    inst = max(names_by_inst, key=lambda i: len(names_by_inst[i] & names)) if names_by_inst else None
    tanks = [g for g, r in players.items() if r['role'] == 'tank']
    hits = con.execute("""select guid, t, x, y from event where subsystem='Combat' and feature='metrics' and type='spellhit'
        and json_extract(payload,'$.spell')=1288554 and t between ? and ? order by t""", (p['opened_ms'], p['ended_ms'])).fetchall()
    dur = (p['ended_ms'] - p['opened_ms']) / 1000.0
    dd = [h for h in hits if h['guid'] in players and players[h['guid']]['role'] == 'dps']
    ddq = [h for h in hits if h['guid'] in players and players[h['guid']]['queued_role'] == 'dps']
    by_at = defaultdict(int); bins = defaultdict(int); by_ctx = defaultdict(int); by_target = defaultdict(int); victims = defaultdict(int)
    for h in dd:
        pr = players[h['guid']]
        tp = (h['t'] - p['opened_ms']) / 1000.0
        bins[int(tp // 30) * 30] += 1
        cl = [ct for ct in casts[(inst, pr['name'])] if ct[0] <= tp + 1.0]
        at = cl[-1][1] if cl else 0
        by_at[at] += 1
        sp = spirit_positions(inst, tp)
        near = min((math.hypot(h['x'] - sx, h['y'] - sy) for sx, sy, _ in sp), default=-1)
        well_yd = math.hypot(h['x'] - WELL[0], h['y'] - WELL[1])
        st = last_event(h['guid'], h['t'], ['Combat.encounter.stand'], 5000)
        target = json.loads(st['payload']).get('target', '?') if st else '-'
        kind = json.loads(st['payload']).get('kind', '?') if st else '-'
        by_target[f'{kind}->{target}'] += 1
        mv = last_event(h['guid'], h['t'], ['Movement.owner.claim', 'Combat.encounter.move', 'Combat.avoid.hazard', 'Combat.encounter.stand_walk'])
        if mv:
            pl = json.loads(mv['payload'])
            ctx = mv['k'] + ':' + str(pl.get('owner') or pl.get('why') or pl.get('what') or pl.get('trigger'))
        else:
            ctx = 'none'
        by_ctx[ctx] += 1
        victims[pr['name']] += 1
        tpos = [last_pos(g, h['t']) for g in tanks]
        if rows_out:
            print(f"enc{p['id']} i{inst} t={tp:6.1f} {pr['name']:13s} {kind:6s} tgt={target[:18]:18s} at={at} pos=({h['x']:.1f},{h['y']:.1f}) well_yd={well_yd:5.1f} "
                  f"spirit_yd={near:5.1f} tanks={';'.join(f'({a:.0f},{b:.0f})' if a is not None else '-' for a, b in [tp_ or (None, None) for tp_ in tpos])} ctx={ctx}")
    summary.append((p['id'], inst, dur, len([h for h in hits if h["guid"] in players]), len(dd), len(ddq), len(dd) / dur * 60, dict(by_at), dict(sorted(bins.items())),
                    dict(sorted(by_ctx.items(), key=lambda kv: -kv[1])), dict(sorted(by_target.items(), key=lambda kv: -kv[1])), len(victims), len(steps[inst])))

for s in summary:
    print(f"enc{s[0]} i{s[1]} dur={s[2]:.1f}s all={s[3]} dd(spec role)={s[4]} dd(queued role)={s[5]} dd/min={s[6]:.1f} dd_victims={s[11]} entwined_steps={s[12]}")
    print(f"   areatrigger {s[7]}  bins30s {s[8]}")
    print(f"   victim stand kind->target {s[10]}")
    print(f"   victim last move event (3 s) {s[9]}")

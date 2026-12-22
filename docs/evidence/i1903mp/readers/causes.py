#!/usr/bin/env python3
"""causes.py DB:RUN[,RUN] ...: the target orders of damage dealers that brought no hit (closed after 0.5 s or more, or refused for range), by what held the
member for at least half of the order's time, and what the corrected rules do with each. It replays the recorded orders, not the fight:
  gate      refused in the moment the melee gate found no place beside the creature: not given
  recovery  the recovery owns the member (running back, wipe); errand: a boon, gate, hold or passage has it: not given
  draw      the member stands at the wait point of a gather and the stand has not begun (no `stack` order in the time): not given, an escort is
  shelter   the member holds its shelter: given only for what it reaches from there (the reach is not recorded)
  other     none of these. `over`: held longer than 6 s and hits on other creatures: ends then (its walk is not recorded, and comes on top)"""
import sys, json, sqlite3, collections as C, os
from multiprocessing import Pool
from orders import load
ERRAND = {'boon', 'gate:use', 'passage', 'hold'}
def one(arg):
    n, orders = load(arg); path, runs = arg.split(':'); db = sqlite3.connect(f'file:{path}?immutable=1', uri=True)
    span, open_, gate = C.defaultdict(list), {}, C.defaultdict(list)
    for run, t, g, pl in db.execute(f"select run_id,t,guid,payload from event where run_id in ({runs}) and map=2825 and subsystem='Group' and feature='controller' and type='order' order by id"):
        p = json.loads(pl); s = p.get('step'); kind = p['kind'] + (f':{s}' if s else '')
        if p['kind'] not in ('recovery', 'boon', 'gate', 'hold', 'passage', 'pull_chain', 'shelter'): continue
        k = (run, p['party'], g, p['order_id'])
        if p['state'] in ('issued', 'accepted', 'fired'): open_.setdefault(k, (t, kind))
        elif k in open_: a, kind = open_.pop(k); span[run, g].append((a, t, kind))
    for (run, _, g, _), (a, kind) in open_.items(): span[run, g].append((a, a + 10000, kind))
    for run, t, g, pl in db.execute(f"select run_id,t,guid,payload from event where run_id in ({runs}) and map=2825 and subsystem='Group' and feature='pull' and type='melee_gate' order by id"):
        p = json.loads(pl)
        if p.get('what') in ('stand', 'step_out'): gate[run, g].append((t, p.get('target_entry')))
    out = C.defaultdict(lambda: [0, 0.0, 0, 0.0])
    for o in orders:
        ranged = o['state'] == 'refused' and o['reason'] == 'range'
        if o['role'] == 'hold' or not o['end'] or not (ranged or (o['state'] == 'missed' and o['end'] - o['t0'] >= 500)): continue
        a, b = o['t0'], o['end']; d = max(b - a, 1); held = C.Counter()
        for x, y, kind in span[o['run'], o['bot']]: held[kind] += max(0, min(y, b) - max(x, a)) / d
        on = {k for k, v in held.items() if v >= .5}
        if any(e == o['entry'] and a - 100 <= t <= b + 100 for t, e in gate[o['run'], o['bot']]) and ranged: c = 'gate'
        elif any(k.startswith('recovery') for k in on): c = 'recovery'
        elif on & ERRAND: c = 'errand'
        elif o['role'] != 'escort' and 'pull_chain:wait' in on and not held['pull_chain:stack']: c = 'draw'
        elif any(k.startswith('shelter') for k in on): c = 'shelter'
        else: c = 'other'
        r = out[c, o['name']]; r[0] += 1; r[1] += d / 1000
        if c == 'other' and d > 6000 and o['role'] != 'escort' and db.execute("select 1 from event where guid=? and run_id=? and t between ? and ? and subsystem='Combat' and feature='damage' and type='done' limit 1", (o['bot'], o['run'], a, b)).fetchone(): r[2] += 1; r[3] += (d - 6000) / 1000
    return n, len([o for o in orders if o['role'] != 'hold']), dict(out)
if __name__ == '__main__':
    print('archive\tcause\tcreatures (orders)\torders\tseconds\tover\tseconds_over')
    with Pool(5) as p:
        for n, total, out in p.imap(one, sys.argv[1:]):
            by = C.defaultdict(lambda: [0, 0.0, 0, 0.0]); names = C.defaultdict(C.Counter)
            for (c, name), r in out.items():
                by[c] = [x + y for x, y in zip(by[c], r)]; names[c][name] += r[0]
            print(n, 'all orders given', '', total, sep='\t')
            for c, r in sorted(by.items(), key=lambda x: -x[1][0]): print(n, c, ', '.join(f'{a} {b}' for a, b in names[c].most_common(4)), r[0], round(r[1]), r[2], round(r[3]), sep='\t')

#!/usr/bin/env python3
"""late.py ENTRY DB:RUN[,RUN] ...: the creatures of ENTRY that lived 10 s or more after they entered combat without a hit and without an order in those 10 s:
seconds to the first order and first hit, and how far they stood from the party's members (median place at that time)."""
import sys, sqlite3, json, re, collections as C, os, statistics as st
G = re.compile(r'-(\d+)-([0-9A-F]+)$')
def one(arg, entry):
    path, runs = arg.split(':'); db = sqlite3.connect(f'file:{path}?immutable=1', uri=True)
    party, eng, order, hit, dead = {}, {}, {}, {}, {}; pos = C.defaultdict(list)
    rows = db.execute(f"select run_id,t,guid,type,x,y,payload from event where run_id in ({runs}) and map=2825 and ((subsystem='Group' and type in ('order','kill','engaged')) or (subsystem='Combat' and feature='damage' and type='done')) order by t")
    for r, t, g, ty, x, y, pl in rows:
        p = json.loads(pl)
        if ty == 'order':
            P = p.get('party'); party[r, g] = P
            if p.get('kind') == 'target' and p.get('target_entry') == entry and p.get('role') != 'hold': order.setdefault((r, P, p['target_guid']), t)
            continue
        if ty in ('kill', 'engaged'): P = int(p['group'].split('-')[-1], 16); m = G.search(str(p.get('guid')))
        else: P = party.get((r, g)); m = G.search(str(p.get('target_guid')))
        if ty == 'done' and x is not None: pos[r, P].append((t, x, y))
        if not m or int(m[1]) != entry: continue
        k = (r, P, int(m[2], 16))
        if ty == 'engaged': eng.setdefault(k, (t, p.get('x'), p.get('y')))
        elif ty == 'kill': dead.setdefault(k, t)
        else: hit.setdefault(k, t)
    n = os.path.basename(path)[:-7]; late = 0
    for k, (t, x, y) in eng.items():
        o, h, d = (z.get(k) for z in (order, hit, dead))
        if min(v for v in (o, h, d, t + 9e6) if v) - t < 10000: continue
        late += 1; near = [((a - x) ** 2 + (b - y) ** 2) ** .5 for u, a, b in pos[k[0], k[1]] if t + 5000 <= u <= t + 15000]
        f = lambda v: round((v - t) / 1000) if v else '-'
        print(n, *k, f(o), f(h), f(d), round(st.median(near)) if near else '-', sep='\t')
    print(n, 'engaged', len(eng), 'late', late, sep='\t')
print('archive\trun\tparty\tguid\torder_s\thit_s\tdeath_s\tparty_yd')
for a in sys.argv[2:]: one(a, int(sys.argv[1]))

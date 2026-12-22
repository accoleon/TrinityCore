#!/usr/bin/env python3
"""life.py DB:RUN[,RUN] ...: per creature of Den of Nalorakk, the seconds from the first hit on it by the party to its death (killed ones only): count,
median and 90th percentile; and of those a target order named, the seconds from the first order to the first hit of any member."""
import sys, sqlite3, json, re, collections as C, os
from multiprocessing import Pool
G = re.compile(r'-(\d+)-([0-9A-F]+)$')
def q(v, p): v = sorted(v); return v[min(len(v) - 1, int(p * len(v)))] if v else float('nan')
def one(arg):
    path, runs = arg.split(':'); db = sqlite3.connect(f'file:{path}?immutable=1', uri=True)
    party = {(r, g): p for r, g, p in db.execute(f"select distinct run_id,guid,json_extract(payload,'$.group') from event where run_id in ({runs}) and map=2825 and subsystem='Group' and json_extract(payload,'$.group') is not null")}
    first, dead, order, name = {}, {}, {}, {}
    for r, t, g, ty, pl in db.execute(f"select run_id,t,guid,type,payload from event where run_id in ({runs}) and map=2825 and ((subsystem='Combat' and feature='damage' and type='done') or (subsystem='Group' and type in ('order','kill'))) order by id"):
        P = party.get((r, g))
        if not P: continue
        p = json.loads(pl)
        if ty == 'order':
            if p.get('kind') == 'target' and p.get('role') != 'hold': order.setdefault((r, P, p['target_entry'], p['target_guid']), t)
            continue
        m = G.search(str(p.get('target_guid') if ty == 'done' else p.get('guid')))
        if not m: continue
        k = (r, P, int(m[1]), int(m[2], 16))
        if ty == 'done': first.setdefault(k, t); name[k[2]] = p.get('target')
        else: dead.setdefault(k, t)
    L, W = C.defaultdict(list), C.defaultdict(list)
    for k, t in first.items():
        if k in dead and dead[k] >= t: L[k[2]].append((dead[k] - t) / 1000)
        if k in order: W[k[2]].append((t - order[k]) / 1000)
    return os.path.basename(path)[:-7], [(e, name[e], len(v), q(v, .5), q(v, .9), len(W[e]), q(W[e], .5), q(W[e], .9)) for e, v in L.items() if len(v) >= 4]
if __name__ == '__main__':
    print('archive\tentry\tname\tkilled\tlife_median_s\tlife_p90_s\tordered\torder_to_hit_median_s\torder_to_hit_p90_s')
    with Pool(5) as p:
        for a, rows in p.imap(one, sys.argv[1:]):
            for r in sorted(rows): print(a, *[round(x, 1) if isinstance(x, float) else x for x in r], sep='\t')

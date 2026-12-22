#!/usr/bin/env python3
"""silent.py DB... : per party copy, creatures named by a target order, an engage or an engaged row at least twice in a stretch of more than 60 s
in which no hit on them or by them is recorded and no death of theirs; the time in seconds from the first event of the run."""
import sys, sqlite3, json, re, bisect, collections as C, os
from multiprocessing import Pool
G = re.compile(r'^(?:Creature|Vehicle)-\d+-\d+-(\d+)-\d+-(\d+)-([0-9A-F]+)$')
def one(path):
    db = sqlite3.connect(f'file:{path}?immutable=1', uri=True); out = []
    for run, r0 in db.execute('select run_id,min(t) from event group by 1').fetchall():
        hits = C.defaultdict(list); seen = C.defaultdict(list); dead = {}
        party = {}; name = {}
        for g, p in db.execute("select distinct guid,json_extract(payload,'$.group') p from event where run_id=? and map=2825 and p is not null and guid is not null", (run,)): party.update({g: p} if p else {})
        q = "select t,guid,type,feature,payload from event where run_id=? and map=2825 and ((subsystem='Combat' and (type in ('done','taken','engage') or feature='pet')) or (subsystem='Group' and type in ('order','engaged','kill'))) order by id"
        for t, g, ty, fe, pl in db.execute(q, (run,)):
            P = party.get(g)
            if not P: continue
            p = json.loads(pl)
            if ty == 'order':
                if p.get('kind') != 'target' or p.get('role') == 'hold': continue
                k = (P, p['target_entry'], p['target_guid']); name[k[1]] = p.get('target'); seen[k].append((t, 'order')); continue
            s = p.get('target_guid') if ty == 'done' else p.get('source_guid') if ty == 'taken' else p.get('guid')
            m = G.match(str(s) if s else '')
            if not m: continue
            k = (P, int(m[2]), int(m[3], 16))
            if ty in ('done', 'taken'): hits[k].append(t)
            elif ty == 'kill': dead[k] = t
            else: seen[k].append((t, ty)); name[k[1]] = p.get('name')
        for k, v in seen.items():
            h = sorted(hits.get(k, []))
            by = C.defaultdict(list)
            for t, ty in v:
                if k in dead and t > dead[k]: continue
                by[bisect.bisect(h, t)].append((t, ty))
            for n, tt in by.items():
                ts = [t for t, _ in tt]; kinds = '+'.join(f'{c}{ty}' for ty, c in sorted(C.Counter(ty for _, ty in tt).items()))
                a = min(ts); b = max(ts)
                if b - a > 60000: out.append((os.path.basename(path), run, k[0], k[1], name.get(k[1]), k[2], round((a-r0)/1000), round((b-r0)/1000), kinds, n, len(h) - n, round((h[n]-r0)/1000) if n < len(h) else None))
    return out
if __name__ == '__main__':
    print('archive\trun\tparty\tentry\tname\tguid\tfrom_s\tto_s\tnamed_by\thits_before\thits_after\tnext_hit_s', flush=True)
    with Pool(5) as p:
        for rows in p.imap(one, sys.argv[1:]):
            for r in rows: print(*r, sep='\t', flush=True)

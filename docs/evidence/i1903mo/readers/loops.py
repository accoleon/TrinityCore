#!/usr/bin/env python3
"""loops.py DB... : the assist rows of the drop rule against the pick rule, per party copy and creature entry: `rows` = attack and drop rows of
picks dropped as "the party no longer fights it" within 1 s of the pick, `changes` = the same with every re-pick of the same creature by the same
member within 1 s joined to one attack and one drop (what one test for both rules writes at most), and the members' seconds in them."""
import sys, sqlite3, collections as C, os
from multiprocessing import Pool
def one(path):
    db = sqlite3.connect(f'file:{path}?immutable=1', uri=True); out = C.defaultdict(lambda: [0, 0, 0.0])
    grp = {(r, g): p for r, g, p in db.execute("select distinct run_id,guid,json_extract(payload,'$.group') p from event where map=2825 and subsystem='Group' and p<>''")}
    open_ = {}; loop = {}
    def close(k):
        l = loop.pop(k, None)
        if l and l[2] > 2:
            o = out[(k[0], grp.get((k[0], k[1]), '?'), l[3])]; o[0] += l[2]; o[1] += 2; o[2] += (l[1] - l[0]) / 1000
    q = "select run_id,t,guid,json_extract(payload,'$.what'),json_extract(payload,'$.entry'),json_extract(payload,'$.reason') from event where map=2825 and subsystem='Combat' and feature='target' and type='assist' order by id"
    for run, t, g, w, e, r in db.execute(q):
        k = (run, g)
        if w == 'attack': open_[k] = (t, e)
        elif w == 'drop':
            a = open_.pop(k, None)
            if a and a[1] == e and r == 'the party no longer fights it' and t - a[0] <= 1000:
                l = loop.get(k)
                if l and l[3] == e and a[0] - l[1] <= 1000: l[1] = t; l[2] += 2
                else: close(k); loop[k] = [a[0], t, 2, e]
            elif k in loop: close(k)
    for k in list(loop): close(k)
    return [(os.path.basename(path)[:-7], *k, v[0], v[1], round(v[2], 1)) for k, v in out.items()]
if __name__ == '__main__':
    tot = [0, 0, 0.0]; print('archive\trun\tparty\tentry\trows\tchanges\tmember_s')
    with Pool(5) as p:
        for rows in p.imap(one, sys.argv[1:]):
            for r in sorted(rows, key=lambda r: -r[4]):
                tot = [a + b for a, b in zip(tot, r[4:])]
                if r[4] >= 20: print(*r, sep='\t', flush=True)
    print('all', '', '', '', *tot, sep='\t')

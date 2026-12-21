"""Celestial Fortune 216521 on our Brewmasters: per source heal, the share followed by a Celestial Fortune of 0.7x its
amount at the same ms. usage: cfours.py DB RUN"""
import sqlite3, json, sys, collections
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
monks = {n for (n,) in c.execute("select name from bot where class=10")}
by_t = collections.defaultdict(list)
for t, p in c.execute("select t,payload from event where run_id=? and feature='heal' and type='done'", (run,)):
    d = json.loads(p)
    if d.get('target') in monks:
        by_t[(d['target'], t)].append(d)
n = collections.Counter(); hit = collections.Counter()
for k, lst in by_t.items():
    cfs = [d['amount'] for d in lst if d['spell'] == 216521]
    for d in lst:
        if d['spell'] == 216521: continue
        n[d['spell']] += 1
        want = d['amount'] * 0.7
        for i, a in enumerate(cfs):
            if abs(a - want) <= max(2, want * 0.02):
                hit[d['spell']] += 1; cfs.pop(i); break
tot_n = sum(v for s, v in n.items() if s != 143924); tot_h = sum(v for s, v in hit.items() if s != 143924)
print(f"non-Leech heals {tot_n}, paired CF {tot_h}, share {tot_h/max(1,tot_n):.3f}")
for s, v in n.most_common(16): print(f"  {s}: {hit[s]}/{v} = {hit[s]/v:.2f}")

"""Members one Chain Heal lands on (initial cast, 200 ms bins), and how far the members stand from the first."""
import sqlite3,json,collections
for d,r in(('dn','3'),('df','2,3')):
    c=sqlite3.connect(f'{d}.sqlite'); G=collections.defaultdict(set)
    for r_,g,t,p in c.execute(f"select run_id,guid,t,payload from event where run_id in ({r}) and feature='heal' and type='done' and payload like '%:1064,%' order by t"):
        p=json.loads(p)
        k=[x for x in G if x[0]==r_ and x[1]==g and 0<=t-x[2]<1000] if len(G)<1 else None
        L=G.setdefault((r_,g,t//700),set()); L.add(p['target'])
    print(d,sorted(collections.Counter(len(v) for v in G.values()).items()))

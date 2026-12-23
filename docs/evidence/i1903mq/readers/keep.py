"""keep.py DB:RUN ...: the chained gather's drops replayed with the 500 ms the test has to fail: a drop goes when the same member attacks a creature of the same entry again within
that time (the row names the entry, not the creature)."""
import sys,sqlite3,json,collections as C
for a in sys.argv[1:]:
    path,runs=a.split(':'); db=sqlite3.connect(f'file:{path}?immutable=1',uri=True); ev=C.defaultdict(list)
    for r,t,g,p in db.execute(f"select run_id,t,guid,payload from event where run_id in ({runs}) and map=2825 and subsystem='Combat' and feature='target' and type='assist' order by id"): ev[r,g].append((t,json.loads(p)))
    n=gone=short=0
    for v in ev.values():
        for i,(t,q) in enumerate(v):
            if q['what']!='drop' or 'wait point' not in q['reason']: continue
            n+=1; at=next((x for x in reversed(v[:i]) if x[1]['what']=='attack'),None); short+=at is not None and t-at[0]<500
            gone+=any(x[1]['what']=='attack' and x[1]['entry']==q['entry'] and x[0]-t<500 for x in v[i+1:i+8])
    print(a,'drops',n,'within 0.5 s of the attack',short,'taken again within 0.5 s',gone,'left',n-gone)

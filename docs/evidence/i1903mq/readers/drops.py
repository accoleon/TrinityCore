"""drops.py DB:RUN: the chained gather's assist: each attack it took and dropped as out of the reach of the wait point: time held, the way it was taken, what came next."""
import sys,sqlite3,json,collections as C,statistics as S
path,run=sys.argv[1].split(':'); db=sqlite3.connect(f'file:{path}?immutable=1',uri=True)
spec=dict(db.execute('select guid,max(spec) from encounter_player where spec>0 group by 1'))
last={}; held=C.defaultdict(list); nxt=C.Counter(); prev=None; pend={}; same=C.Counter(); n=0; sp=C.Counter(); act=C.Counter()
for t,g,p in db.execute(f"select t,guid,payload from event where run_id in ({run}) and map=2825 and subsystem='Combat' and feature='target' and type='assist' order by id"):
    q=json.loads(p)
    if q['what']=='attack':
        act[q['reason'][:30].rstrip('0123456789 ')]+=1
        if g in pend:
            t1,e=pend.pop(g); d=t-t1
            nxt[('same entry' if e==q['entry'] else 'another'),'<=200ms' if d<=200 else '<=1s' if d<=1000 else 'later', q['reason'][:28].rstrip('0123456789 ')]+=1
        last[g]=(t,q['entry'],q['reason'][:28].rstrip('0123456789 '),q['target'])
    elif q['what']=='drop':
        if 'wait point' in q['reason']:
            n+=1; a=last.get(g); sp[spec.get(g,0)]+=1
            if a: held[a[2]].append((t-a[0])/1000)
            pend[g]=(t,q['entry'])
        else: pend.pop(g,None)
print('attacks by reason',act.most_common(12)); print('drops',n,'by spec',sp.most_common())
for k,v in held.items(): print(k,len(v),'held med %.2f'%S.median(v),'<0.1',sum(x<.1 for x in v),'<0.5',sum(x<.5 for x in v),'<2',sum(x<2 for x in v))
for k,v in nxt.most_common(12): print(v,k)

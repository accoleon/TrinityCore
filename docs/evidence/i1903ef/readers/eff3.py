"""The finished Insatiable Hunger casts behind the stacks of 2 or more at a Feast: how far the nearest member stood, how long the Effigy had
been up, whether a living damage dealer was there, and the damage it had taken in the cast."""
import sqlite3,json,collections,cursesim as C
for d in('dd','df','dn'):
    c=sqlite3.connect(f'{d}.sqlite'); par={(x['run'],x['party']) for x in C.S if x['set']==d}; q=f"run_id in ({','.join(map(str,{r for r,p in par}))})"
    L=collections.defaultdict(list); first={}
    for r,t,p in c.execute(f"select run_id,t,payload from event where {q} and feature='timeline' and type='enemy_cast_begin' and payload like '%:1238801,%' order by t"):
        p=json.loads(p); k=(r,p['instance_id'],p['caster_guid']); first.setdefault(k,t); L[(r,(p.get('nearest') or '')[-2:])].append((t,p.get('nearest_yd',99),(t-first[k])/1000))
    dm=collections.defaultdict(list)
    for r,n,t in c.execute(f"select run_id,b.name,t from event e join bot b using(guid) where {q} and feature='damage' and type='done' and payload like '%:245567,%'"): dm[(r,n[-2:])].append(t)
    dead=collections.defaultdict(list)
    for r,n,t in c.execute(f"select run_id,b.name,t from event e join bot b using(guid) where {q} and feature='damage' and type='taken' and payload like '%\"killed\":true%'"): dead[(r,n[-2:])].append(t)
    F={(z['run'],z['party'],z['t0']) for z in C.S if z['set']==d and (C.stacks(z['m1']) or (0,))[0]>=2}
    k=collections.Counter()
    for r,p,t0 in F:
        for t,y,age in L[(r,p)]:
            if t0-31000<=t<=t0-6000:
                a='nearest member over 40 yd' if y>40 else '10-40 yd' if y>10 else 'within 10 yd'
                b='no damage on any Effigy' if not any(t<=x<=t+6000 for x in dm[(r,p)]) else 'Effigy damaged'
                k[(a,b)]+=1
    print(d,len(F),k.most_common(),'party deaths in the 60 s before, Feasts',sum(any(t0-60000<=x<t0 for x in dead[(r,p)]) for r,p,t0 in F))

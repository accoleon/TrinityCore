import sqlite3,json,collections as C,bisect,math
W='/home/accoleon/wowmidnight-runtime/evidence/i1903lx/work/'
c=sqlite3.connect(f'file:{W}ky.sqlite?mode=ro',uri=True)
H=[]
for t,g,p,x,y in c.execute("select t,guid,payload,x,y from event where run_id=5 and feature='shelter' and type='hold' and t>0 order by t"):
    d=json.loads(p); H.append((t,g,d,x,y))
tank={}
for t,g,d,x,y in H:
    if d['tank']: tank[(d['instance_id'],d['cycle'])]=(d['index'],x,y,d.get('why'),d.get('sheltered'))
S=C.Counter();DD=C.defaultdict(list);ex=[]
nm=dict(c.execute("select guid,class from bot"))
for t,g,d,x,y in H:
    if d['tank'] or nm[g] not in(1,4,11,10) : continue
    tk=tank.get((d['instance_id'],d['cycle']))
    rows=[json.loads(p) for (p,) in c.execute("select payload from event where guid=? and t between ? and ? and feature='rotation' and type='cast' and payload like '%out_of_range%'",(g,t,t+9000))]
    ds=[r['distance']-r['max_range'] for r in rows if r['max_range']<10]
    sw=c.execute("select count(*) from event where guid=? and t between ? and ? and feature='damage' and type='done' and payload like '%\"kind\":\"melee\"%'",(g,t,t+9000)).fetchone()[0]
    ty=c.execute("select avg(x),avg(y) from event where guid=? and t between ? and ? and x is not null",(g,t,t+9000)).fetchone()
    k=('tank '+('same' if tk and tk[0]==d['index'] else 'other' if tk else 'no row'),'fighting' if d['fighting'] else 'no victim','swings' if sw>=3 else 'no swings'); S[k]+=1
    if ds: DD[k].append(sorted(ds)[len(ds)//2])
    if tk and len(ex)<0: ex.append((k,d))
for k,v in S.most_common(): print(v,k,[round(q,1) for q in sorted(DD[k])])
print('tank index/why/sheltered, tank xy vs member xy at wind start')
n=0
for t,g,d,x,y in H:
    if d['tank'] or nm[g]!=1 or not d['fighting']: continue
    k=(d['instance_id'],d['cycle']); tk=[(q,z) for q,z in zip(H,H) if q[2]['tank'] and (q[2]['instance_id'],q[2]['cycle'])==k]
    if tk:
        q=tk[0][0]; print(k,'member',d['index'],round(x),round(y),d.get('spot_yd'),'| tank',q[2]['index'],round(q[3]),round(q[4]),q[2]['sheltered'],q[2].get('spot_yd'),q[2]['victim'],'| victim',d['victim'],q[2].get('why')); n+=1
        if n>22: break

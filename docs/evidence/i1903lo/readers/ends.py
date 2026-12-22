import sqlite3,json,collections as C,bisect,statistics as st
c=sqlite3.connect('file:kd.sqlite?mode=ro',uri=True)
N=C.Counter(); E=C.Counter(); alone=C.Counter(); lag=[]
for run in(8,12,13,15):
    F=C.defaultdict(list); X=C.defaultdict(list)
    ends=C.defaultdict(list)
    for g,t,p in c.execute("select guid,t,payload from event where run_id=? and type='fight_end' and payload not like '%225982%'",(run,)): ends[g].append((t/1000,json.loads(p)['ms']/1000))
    for g,t,p in c.execute("select guid,t,payload from event where run_id=? and type in('cast_verified','cast_unverified') and (payload like '%\"spell\":167105,%' or payload like '%\"spell\":107574,%' or payload like '%\"spell\":1277933,%')",(run,)):
        d=json.loads(p); X[g,d['spell']].append((t-(d.get('read_ms') or 0))/1000)
    for (g,s),ts in X.items():
        for t in sorted(set(ts)):
            z=[(e,l) for e,l in ends[g] if e-l-1<=t<=e]
            if not z: continue
            e,l=z[0]; N[s]+=1; E[s]+= e-t<=10 and l>12
            if s==107574:
                cs=X[g,167105]; near=min((abs(u-t) for u in cs),default=99); up=any(0<=t-u<=10 or 0<=u-t<=3 for u in cs); alone['up' if up else 'without']+=1
print({n:(N[i],E[i]) for i,n in((167105,'Colossus Smash: casts, of them in a fight\'s last 10 s'),(107574,'Avatar'),(1277933,'Preparation'))}); print('Avatar with Colossus Smash within its 10 s or 3 s ahead',alone)

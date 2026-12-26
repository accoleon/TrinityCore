import sqlite3,math,statistics as S,collections as C,sys
for n in ('od','oh','ok'):
    d=sqlite3.connect(f'file:{n}.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; o=[];sl=[]
    for ki,inst,st in d.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
        U=C.defaultdict(list)
        for r in d.execute('select unit,t,x/100.0,y/100.0,flags from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,st,st+66000)): U[r[0]].append(r[1:])
        for u,v in U.items():
            for a,b in zip(v,v[2:]):
                dt=(b[0]-a[0])/1000
                if 1.5<dt<3:
                    x=math.dist(a[1:3],b[1:3])/dt
                    if x>3: o.append(x)
    print(n,len(o),'2-sample speed',[round(x,1) for x in S.quantiles(o,n=10)],'hist',sorted(C.Counter(round(x*2)/2 for x in o).items()))

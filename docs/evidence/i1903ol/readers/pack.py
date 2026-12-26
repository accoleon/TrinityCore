import sqlite3,bisect,math,json,statistics as S,sys,collections as C
LOG={14:(0,0),20:(0,2),24:(1,5),28:(0,6),30:(5,11),32:(0,11),34:(0,13),36:(3,13),38:(4,12),40:(7,13),42:(15,18),44:(17,19),46:(17,18)}
LY={14:4990,20:5013,24:5050,28:5092,30:5115,32:5138,34:5159,36:5174,38:5145,40:5138,42:5141,44:5143,46:5146}
G=list(range(14,64,2)); print('LOG   -y',*[f'{LY.get(g,0):6d}' for g in G]); print('LOG near',*[f"{'/'.join(map(str,LOG[g])) if g in LOG else '-':>6s}" for g in G])
for db in('oh','ok','ol'):
    d=sqlite3.connect(f'file:{db}.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    N=C.defaultdict(list); Y=C.defaultdict(list); drawn=C.defaultdict(list)
    for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440' order by 2",(run,)).fetchall():
        tank,=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()
        P=d.execute('select t,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,tank,st,st+66000)).fetchall(); I=[p[0] for p in P]
        U=C.defaultdict(list)
        for u,t,x,y,hp in d.execute('select unit,t,x/100.0,y/100.0,hp from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,st,st+66000)): U[u].append((t,x,y,hp))
        beg=dict(d.execute('select unit,min(begin_ms) from creature_combat where run_id=? and instance_id=? group by 1',(run,inst)))
        end=dict(d.execute('select unit,max(coalesce(end_ms,9e18)) from creature_combat where run_id=? and instance_id=? group by 1',(run,inst)))
        for g in G:
            t=st+g*1000; p=P[min(len(P)-1,bisect.bisect_left(I,t))]; n=k=0
            for u,v in U.items():
                if beg.get(u,9e18)>t or end.get(u,9e18)<t: continue
                j=min(v,key=lambda z:abs(z[0]-t)); k+=1; n+=abs(j[0]-t)<2500 and math.dist(p[1:],j[1:3])<=8
            N[g].append(n); drawn[g].append(k); Y[g].append(-p[2])
    print(db,'   -y',*[f'{S.median(Y[g]):6.0f}' for g in G]); print(db,' near',*[f'{S.median(N[g]):.0f}/{S.median(drawn[g]):.0f}'.rjust(6) for g in G]); print(db,'max-y',*[f'{max(Y[g]):6.0f}' for g in G])

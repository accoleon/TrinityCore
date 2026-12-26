import pickle,sqlite3,math,json,collections as C
# logs: bearers of Earthquake: distance between the two members struck at one landing; double strikes on one member within 1 s
for x in ('24953478','23320902','24460440','23351536','26582959','26019547','27677950'):
    d=pickle.load(open(f'/tmp/qe/log-{x}.pkl','rb')); T=d['T']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000
    H=sorted((fs(e),e['targetID'],e['x']/100,e['y']/100) for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID')==1247366 and e.get('targetID') in pl and 'x' in e and (e.get('maxHitPoints')or 0)>1000)
    G=[]
    for h in H:
        if G and h[0]-G[-1][0][0]<1.5: G[-1].append(h)
        else: G.append([h])
    print('log',x,[ (len(g),len({h[1] for h in g}),round(math.dist(g[0][2:],g[1][2:])) if len(g)>1 else None) for g in G])
c=sqlite3.connect('/tmp/ry/rp/bots-events.sqlite')
for i,s0,rt in c.execute('select instance_id,started_ms,route from keystone_run order by instance_id').fetchall():
    H=[((t-s0)/1e3,g,x/100,y/100) for t,g,x,y in c.execute('select t,guid,x,y from damage_taken where instance_id=? and spell=1247366 order by t',(i,))]
    G=[]
    for h in H:
        if G and h[0]-G[-1][0][0]<1.5: G[-1].append(h)
        else: G.append([h])
    print('wave',i,rt,[ (round(g[0][0]),len(g),len({h[1] for h in g}),round(math.dist(g[0][2:],g[1][2:])) if len(g)>1 else None) for g in G])
i=9; s0=c.execute('select started_ms from keystone_run where instance_id=9').fetchone()[0]
nm=dict(c.execute('select guid,name from bot'))
for t,g,p in c.execute("select t,guid,payload from event_row where instance_id=9 and feature='avoid' and payload like '%\"what\":\"carried%' and t between ? and ?",(s0+246000,s0+254000)): print(round((t-s0)/1e3,1),nm[g],p[:420])
for t,g,x,y in c.execute("select t,guid,x,y from member_sample where instance_id=9 and t between ? and ? order by t",(s0+247500,s0+252500)): print(round((t-s0)/1e3,1),nm[g][:5],x/100,y/100,end=' | ')

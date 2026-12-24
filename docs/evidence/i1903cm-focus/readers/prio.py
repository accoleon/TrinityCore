import sqlite3,collections,json,sys
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); R=int(sys.argv[2])
un=dict(q.execute("select id,entry from unit"))
nm=dict(q.execute("select entry,name from unit"))
tot=collections.Counter(); hpAt=collections.defaultdict(list)
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(R,)).fetchall():
    L=collections.defaultdict(list)
    for t,u in q.execute("select t,target from damage_done where run_id=? and instance_id=?",(R,i)):
        if un.get(u)==241869: L[u].append(t)
    W=[(min(v),max(v)) for v in L.values()]
    ev=[(t,json.loads(p)) for t,p in q.execute("select t,payload from event_row where run_id=? and type='priority_enemy' and json_extract(payload,'$.instance_id')=? order by t",(R,i))]
    for (t,d),(t2,_) in zip(ev,ev[1:]+[(max((b for a,b in W),default=0),0)]):
        ov=sum(max(0,min(t2,b)-max(t,a)) for a,b in W)
        if ov: tot[nm.get(d['entry'])]+=ov/1000
        if any(a<=t<=b for a,b in W):
            h=q.execute("select c.hp*1.0/c.max_hp from creature_sample c join unit n on n.id=c.unit where c.run_id=? and c.instance_id=? and n.entry=241869 and c.t between ? and ? limit 1",(R,i,t-1500,t+1500)).fetchone()
            if h: hpAt[nm[d['entry']]].append(round(100*h[0]))
print(tot.most_common()); print({k:sorted(v) for k,v in hpAt.items()})
print(q.execute("select u.entry,u.name,max(c.max_hp),count(*) from creature_combat c join unit u on u.id=c.unit where run_id=? and u.entry in (241869,241911,241872,241874,241876,246591) group by 1",(R,)).fetchall())

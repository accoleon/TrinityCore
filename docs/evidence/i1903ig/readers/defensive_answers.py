# what each defensive order answers (driver spell of the order's hit) and what stood 90 s back at the first death
import json,sqlite3,sys,collections
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=sys.argv[2]; seen=set(); D=collections.Counter(); secs=0
for e,a,b,res in c.execute("select id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms",(run,)).fetchall():
    m=dict(c.execute("select guid,name from encounter_player where encounter=?",(e,)))
    if not m or frozenset(m) in seen: continue
    seen.add(frozenset(m)); q=','.join(map(str,m))
    d=c.execute(f"select t,guid from event where run_id=? and guid in({q}) and type='died' and t between ? and ? order by t limit 1",(run,a,b)).fetchone(); end=d[0] if d else b; secs+=(end-a)/1e3
    O={}
    for t,g,p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and t between ? and ? and type='defensive_hit' order by t",(run,a,end)):
        j=json.loads(p)
        if j.get('order_id') and j['order_state']=='landed': O[j['order_id']]=j
        if j.get('no_defensive'): D['no defensive ready',m[g][:6],j['driver_spell']]+=1
    for j in O.values(): D['landed',j['member'][:6],j['spell'],j['driver_spell']]+=1
print('==',run,round(secs)); 
for k,v in sorted(D.items(),key=str): print('  ',*k,v,round(v/secs*60,2))

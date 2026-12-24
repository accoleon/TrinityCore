import sqlite3,json,sys
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True)
for i,s in q.execute("select instance_id,started_ms from keystone_run order by 1").fetchall():
    rows=[(t,y,json.loads(p)) for t,y,p in q.execute("select t,type,payload from event_row where coalesce(instance_id,json_extract(payload,'$.instance_id'))=? and type in('enemy_cast','enemy_cast_begin','order','kick_unassigned','stop_order','kick_refused') order by t,id",(i,))]
    for t,y,p in rows:
        if y!='enemy_cast' or p['spell']!=1297696 or t>s+420000: continue
        b=[(a,x) for a,yy,x in rows if yy=='enemy_cast_begin' and x['spell']==1297696 and x['caster_guid']==p['caster_guid'] and t-4000<a<t]
        if not b: print(i,(t-s)/1000,'no begin');continue
        a0,x0=b[-1]; c=x0['cast_id']
        o=[(round((a-a0)/1000,1),x['bot'][:6],x['state'],x['reason'],'step' if x['step_in'] else '') for a,yy,x in rows if yy=='order' and x.get('kind')=='kick' and x['cast_id']==c]
        u=[(round((a-a0)/1000,1),x['why']) for a,yy,x in rows if yy=='kick_unassigned' and x['cast_id']==c]
        dead=[r[0] for r in q.execute("select b.name from event_row e join bot b on b.guid=e.guid where type='died' and feature='death' and e.instance_id=? and t between ? and ?",(i,a0-60000,a0))]
        print(i,round((a0-s)/1000,1),'nearest',x0.get('nearest','')[:6],round(x0.get('nearest_yd',0)),'dead',len(dead),o,u)

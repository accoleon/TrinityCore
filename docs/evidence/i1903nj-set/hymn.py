import sqlite3,json,math
c=sqlite3.connect('file:w/bots-events.sqlite?mode=ro',uri=True)
R=c.execute("select k.instance_id,e.t,e.guid,k.started_ms from event_row e join keystone_run k on k.run_id=6 and k.instance_id=e.instance_id where e.run_id=6 and e.type='order' and json_extract(e.payload,'$.spell_name')='Divine Hymn' and json_extract(e.payload,'$.reason')='busy' and e.t<k.started_ms+260000 order by 1,2").fetchall()
for i,t,g,s in R:
    h=c.execute("select guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=6 and k.instance_id=? and role like 'heal%'",(i,)).fetchone()[0]
    print('==',i,round((t-s)/1000,1)); P=c.execute('select t,x/100.0,y/100.0,hp*100/max_hp from member_sample where run_id=6 and guid=? and t between ? and ? order by t',(h,t-3500,t+800)).fetchall()
    print('  pos',[(round((a-t)/1000,1),round(x),round(y),hp) for a,x,y,hp in P])
    for a,f,ty,p in c.execute("select t,feature,type,payload from event_row where run_id=6 and guid=? and t between ? and ? order by t",(h,t-3000,t+100)):
        if (ty=='nothing') or f in ('metrics','consumable','trinket') or ty in('aura',): continue
        d=json.loads(p); print('  ',round((a-t)/1000,2),f+'/'+ty,{k:d[k] for k in ('spell','spell_name','what','why','caller','reason','result','state','kind','owner','cast_result','line','caster','target') if k in d})

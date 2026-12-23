import sqlite3,json,sys
db=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro',uri=True)
enc=db.execute("select id,instance_id,opened_ms,ended_ms,result,encounter_id,difficulty from encounter where encounter_id=3209 order by opened_ms").fetchall()
for e in enc:
    print('=====',e)
    print([(n,sp,ro) for n,sp,ro in db.execute("select name,spec,role from encounter_player where encounter=?",(e[0],))])
    for t,ty,p in db.execute("select t,type,payload from event where run_id=3 and feature in('controller','encounter') and type in('cooldown_plan','raid_cooldown_cast') and t between ? and ? order by t",(e[2]-2000,e[3]+1000)):
        d=json.loads(p)
        if ty=='cooldown_plan':
            if d.get('instance')!=e[1]: continue
            print('%6.1f %-9s %s drv %s eta %s w %.0f proj %.0f cov %.2f %s %s st %s %s'%((t-e[2])/1000,d['what'],d.get('entry'),d['driver'],d['eta_ms'],d['weight'],d['projected'],d.get('cover') or 0,d.get('bot'),d.get('spell'),d.get('status'),d['reason']))
        else: print('%6.1f CAST %s'%((t-e[2])/1000,p[:150])) if d.get('caster_entry')==246404 else 0

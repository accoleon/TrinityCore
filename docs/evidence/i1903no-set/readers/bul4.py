import sqlite3,json,collections
db=sqlite3.connect('file:/tmp/nl/w/bots-events.sqlite?mode=ro',uri=True)
run=db.execute('select max(run_id) from keystone_run').fetchone()[0]
for i,s,k,rt in db.execute("select instance_id,started_ms,id,route from keystone_run where run_id=? and route like '%27677950'",(run,)).fetchall():
    for g,n,sp,ro in db.execute("select guid,name,spec,role from keystone_member where keystone_run=?",(k,)).fetchall():
        c=[]
        for t,y,p in db.execute("select t,type,payload from event_row where run_id=? and instance_id=? and guid=? and type in ('cast','cast_verified') and t between ? and ?",(run,i,g,s-5000,s+130000)):
            d=json.loads(p)
            if str(d.get('spell')) in ('432459','432472','375576'): c.append((round((t-s)/1000,1),d.get('spell'),y[:6],d.get('target')))
        if c: print(i,sp,ro,c)
        A=[(round((a-s)/1000,1),b,c_,st,e,ca==g) for a,b,c_,st,e,ca in db.execute('select t,spell,what,stacks,duration_ms,caster from member_aura where run_id=? and guid=? and spell in (432607,432496,432502) and t between ? and ?',(run,g,s,s+130000))]
        print('   auras',sp,A[:24])

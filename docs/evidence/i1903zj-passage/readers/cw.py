import sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}.sqlite?mode=ro',uri=True)
M={g:(n[-2:],s,k) for k,g,n,s in c.execute('select keystone_run,guid,name,spec from keystone_member')}
S={65:'Pal',71:'Arms',250:'Blood',261:'Sub',262:'Ele'}
un=dict((r[0],r[1:]) for r in c.execute('select id,name,guid from unit')) if 'guid' in [r[1] for r in c.execute('pragma table_info(unit)')] else {r[0]:(r[1],None) for r in c.execute('select id,name from unit')}
f=lambda v:(un.get(v) or (v,))[0]
for t,g in c.execute("select t,guid from event_row where feature='passage' and type='cast' and json_extract(payload,'$.spell')=114018 order by t").fetchall():
    k=M[g][2]; run,inst=c.execute('select run_id,instance_id from keystone_run where id=?',(k,)).fetchone()
    o=[]
    for r in c.execute('select b.begin_ms,b.unit,b.begin_x,b.begin_y,w.how,w.enemy,w.owner,w.enemy_yd,w.enemy_x,w.enemy_y,w.notice_yd,w.caller from creature_woken w join creature_combat b on b.id=w.combat where w.run_id=? and w.instance_id=? and b.begin_ms between ? and ? order by 1',(run,inst,t-300,t+15800)):
        o.append((round((r[0]-t)/1000,2),f(r[1]),round(r[2]),round(r[3]),r[4],f(r[5]),f(r[6]),*(round(v,1) if isinstance(v,float) else v for v in r[7:])))
    print(M[g][0]); [print('   ',x) for x in o[:3]]

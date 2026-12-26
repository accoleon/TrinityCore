# per key of 24460440 (first gather): from the stand on, which creatures in the fight are farther than 8 yd from the tank, by second
import sqlite3,json,math,bisect,sys,collections as C
db,route=sys.argv[1:3]; d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
N={i:(e,n,g) for i,e,n,g in d.execute('select id,entry,name,guid from unit')} if 'guid' in [c[1] for c in d.execute('pragma table_info(unit)')] else {i:(e,n,0) for i,e,n in d.execute('select id,entry,name from unit')}
for ki,inst,st in d.execute('select id,instance_id,started_ms from keystone_run where run_id=? and route=? order by 2',(run,route)).fetchall():
    M=d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)).fetchall(); tank=next(g for g,s in M if s in(268,250,66,73,104,581))
    stood=next((t for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' and t>=? order by t",(run,inst,st)) if json.loads(p)['result']=='stood'),None)
    if not stood: continue
    print('== key',inst,(stood-st)/1000)
    for s in range(-3,15):
        t=stood+s*1000; tx=d.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,tank,t)).fetchone()
        fight=[u for u, in d.execute('select distinct unit from creature_combat where run_id=? and instance_id=? and begin_ms<=? and (end_ms is null or end_ms>?) and begin_ms>=?',(run,inst,t,t,st))]
        near=0; far=[]
        for u in fight:
            p=d.execute('select x/100.0,y/100.0,hp*100/max_hp from creature_sample where instance_id=? and t between ? and ? and unit=? order by t desc limit 1',(inst,t-3000,t,u)).fetchone()
            if not p: far.append((N[u][1][:9],'?')); continue
            dd=math.dist(p[:2],tx)
            if dd<=8: near+=1
            else: far.append((N[u][1][:9],round(dd)))
        print(f' {s:3d} near {near}/{len(fight)} far',' '.join(f'{a}:{b}' for a,b in sorted(far,key=str)))

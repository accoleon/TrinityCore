"""nearest.py DB: per key up to the first ridge blow: the nearest any member came to the standing pack the guide avoids while it slept (yd, second, spec, place), and the tank's winds met out of combat: sheltered, or walking to a creature that did not fight."""
import sqlite3,sys,math,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True);P=[(4509.5,-5476.5),(4512.5,-5488.5),(4502.05,-5487.26)]
R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(R,)).fetchall():
    M={g:(n,sp,r) for g,n,sp,r in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
    w=c.execute("select min(begin_ms) from creature_combat where run_id=? and instance_id=? and begin_ms>=? and begin_x between 4500 and 4515 and begin_y between -5490 and -5475 and unit in (select id from unit where entry in(241876,241911))",(R,i,s)).fetchone()[0]
    o=c.execute('select min(begin_ms) from creature_combat where run_id=? and instance_id=? and begin_ms>=? and begin_x between 4455 and 4540 and begin_y between -5432 and -5285 and not (begin_y<-5400 and unit in (select id from unit where entry=241876))',(R,i,s)).fetchone()[0]
    e=min(x for x in (w,o) if x);b=min((min(math.dist((x/100,y/100),p) for p in P),(t-s)//1000,M[g][1],x//100,y//100) for g in M for t,x,y in c.execute('select t,x,y from member_sample where run_id=? and guid=? and t between ? and ?',(R,g,s,e)))
    h=[]
    for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='hold' and t<? and guid=?",(R,i,o,next(g for g in M if M[g][2]=='tank'))):
        d=json.loads(p)
        if not c.execute('select count(*) from creature_combat where run_id=? and instance_id=? and begin_ms<=? and (end_ms is null or end_ms>=?)',(R,i,t,t)).fetchone()[0]: h.append(((t-s)//1000,'sheltered' if d['sheltered'] else 'out: '+str(d.get('why')),d.get('victim')))
    print(next(iter(M.values()))[0][-2:],f'nearest {b[0]:.0f} yd at {b[1]} s, {b[2]} at ({b[3]},{b[4]})','WOKEN at %d s'%((w-s)//1000) if w and w<o+60000 else 'never woken','| winds out of combat',h)

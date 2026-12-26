"""joins.py DB: every Glacial Revenant and Terra Rumbler that began to fight between the snow field and the ridge: second, spot, the nearest members, first blow either way, who else fought within 12 yd."""
import sqlite3,json,sys,math,collections as C
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
U={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
SP={'Blood':0}
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(R,)).fetchall():
    M={g:(n,sp) for g,n,sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
    lab=next(iter(M.values()))[0][-2:]; G=','.join(map(str,M))
    cc=c.execute('select unit,begin_ms,end_ms,end_by,begin_x,begin_y from creature_combat where run_id=? and instance_id=? and begin_ms>=? order by begin_ms',(R,i,s)).fetchall()
    ridge=min((x[1] for x in cc if 4455<x[4]<4540 and -5432<x[5]<-5285 and not (U[x[0]][0]==241876 and x[5]<-5400)),default=0)
    print('==',lab,'ridge',round((ridge-s)/1000))
    done=set()
    for u,b,e,by,x,y in cc:
        if U[u][0] not in(241876,241911) or not(4430<x<4535 and -5540<y<-5400) or u in done: continue
        done.add(u)
        pos=[]
        for g in M:
            r=c.execute('select t,x,y,z from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1',(R,g,b-2500,b+2500,b)).fetchone()
            if r: pos.append((round(math.dist((x,y),(r[1]/100,r[2]/100))),M[g][1],round(r[1]/100),round(r[2]/100)))
        pos.sort()
        d=c.execute(f'select t,guid,spell from damage_done where run_id=? and target=? and guid in ({G}) and t between ? and ? order by t limit 1',(R,u,b-1500,b+30000)).fetchone()
        t=c.execute(f'select t,guid,spell from damage_taken where run_id=? and source=? and guid in ({G}) and t between ? and ? order by t limit 1',(R,u,b-1500,b+30000)).fetchone()
        near=[f"{U[v][1]}@{(b2-b)/1000:+.1f}s {math.dist((x,y),(x2,y2)):.0f}y" for v,b2,e2,_,x2,y2 in cc if v!=u and b2<=b+50 and b2>b-4000]
        f=lambda q:None if not q else f"{(q[0]-b)/1000:+.1f}s {M[q[1]][1]} sp{q[2]}"
        print(f" {(b-s)/1000:.1f} ({(b-ridge)/1000:+.0f}) {U[u][1]} #{u} ({x:.0f},{y:.0f}) {by} {((e or b)-b)//1000}s | near {pos[:5]} | ours {f(d)} | his {f(t)} | began before {near[:5]}")

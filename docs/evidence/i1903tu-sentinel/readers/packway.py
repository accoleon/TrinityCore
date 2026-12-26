"""packway.py DB BOSS [T0 T1]: second by second from the boss's first blow: tank to boss, and each living creature of the fight: entry, yards to the tank, to the boss, spell it casts, health."""
import sqlite3,sys,math,collections as C
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); entry=int(sys.argv[2]); T0,T1=(float(x) for x in (sys.argv[3:5] or (-4,20)))
for k,i,run in c.execute("select id,instance_id,run_id from keystone_run").fetchall():
    b=c.execute("select x.begin_ms from creature_combat x join unit u on u.id=x.unit where instance_id=? and u.entry=? order by 1 limit 1",(i,entry)).fetchone()
    if not b: continue
    b=b[0]; tk,nm=c.execute("select guid,name from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
    P={(t-b)//1000:(x/100,y/100) for t,x,y in c.execute("select t,x,y from member_sample where run_id=? and guid=? and t between ? and ? order by t desc",(run,tk,b+T0*1000,b+T1*1000))}
    U=C.defaultdict(dict)
    for t,u,e,x,y,hp,mh,sp,tg in c.execute("select t,unit,u.entry,x/100.0,y/100.0,hp,max_hp,spell,target from creature_sample join unit u on u.id=unit where instance_id=? and t between ? and ? and u.entry not in(244696) order by t",(i,b+T0*1000,b+T1*1000)): U[(t-b)//1000][u]=(e,x,y,hp*100/max(1,mh),sp)
    print('==',nm[-2:],i)
    for s in sorted(U):
        if s not in P: continue
        p=P[s]; B=next((v for v in U[s].values() if v[0]==entry),None); bd=lambda v:round(math.dist(v[1:3],B[1:3])) if B else '-'
        print(f'{s:+d} tank {p[0]:.0f},{p[1]:.0f} boss {round(math.dist(p,B[1:3])) if B else "-"} |',' '.join(f'{str(v[0])[-3:]}:{math.dist(p,v[1:3]):.0f}/{bd(v)}'+(f'c{v[4]}' if v[4] else '') for u,v in sorted(U[s].items()) if v[0]!=entry and v[3]>0))

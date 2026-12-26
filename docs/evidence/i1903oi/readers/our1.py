# our keys of one route, second by second: tank and dealers, the wait place, what walks them
import sqlite3,json,math,bisect,sys,collections as C
db,route,n,A,B=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]),int(sys.argv[5])
d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
SP={65:'Holy',268:'Brew',62:'Arcane',261:'Sub',266:'Demo'}
for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route=? order by 2",(run,route)).fetchall():
    if n!='all' and str(inst) not in n.split(','): continue
    M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)).fetchall()); tank=next(g for g,s in M.items() if s==268)
    print('=== key',inst)
    P={g:d.execute('select t,x/100.0,y/100.0,hp*100/max_hp,flags from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,st-1000,st+B*1000+3000)).fetchall() for g in M}
    def at(g,t):
        v=P[g]; i=min(len(v)-1,bisect.bisect_left([z[0] for z in v],t)); return v[i]
    for s in range(A,B,1 if len(sys.argv)<7 else int(sys.argv[6])):
        a=at(tank,st+s*1000); row=f'{s:3d} T({a[1]:.0f},{a[2]:.0f})'
        for g,sp in M.items():
            if sp in(268,65): continue
            p=at(g,st+s*1000); q=at(g,st+s*1000+1000); row+=f' | {SP.get(sp,sp)}({p[1]:.0f},{p[2]:.0f}) d{math.dist(p[1:3],a[1:3]):.0f} v{math.dist(p[1:3],q[1:3]):.0f}'
        print(row)

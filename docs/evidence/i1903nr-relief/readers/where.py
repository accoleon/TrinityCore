import sqlite3,sys,math
db,run,suf,a,b,st=sys.argv[1],int(sys.argv[2]),sys.argv[3],int(sys.argv[4]),int(sys.argv[5]),int(sys.argv[6])
c=sqlite3.connect('file:%s?mode=ro'%db,uri=True)
k,i,s=next(r for r in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall() if c.execute('select 1 from keystone_member where keystone_run=? and name like ?',(r[0],'%'+suf)).fetchone())
M=c.execute('select guid,name,spec,role from keystone_member where keystone_run=? order by role desc',(k,)).fetchall()
for q in range(a,b,st):
    P={g:c.execute('select x,y,hp,max_hp,flags from member_sample where run_id=? and guid=? and t between ? and ? order by t limit 1',(run,g,s+q*1000,s+q*1000+999)).fetchone() for g,*_ in M}
    T=P[[m[0] for m in M if m[3]=='tank'][0]]
    if not T: continue
    C={u:(x,y,h/m) for u,x,y,h,m in c.execute('select unit,x,y,hp,max_hp from creature_sample where run_id=? and instance_id=? and t between ? and ?',(run,i,s+q*1000,s+q*1000+999)) if h and m>1e6}
    d=sorted(math.hypot(x-T[0],y-T[1])/100 for x,y,_ in C.values())
    n5=sum(z<8 for z in d); print(q,'tank (%.0f,%.0f)'%(T[0]/100,T[1]/100),' '.join('%s %3.0fyd %3d%%'%({'tank':'T','healer':'H'}.get(r,str(sp)),math.hypot(P[g][0]-T[0],P[g][1]-T[1])/100,100*P[g][2]//P[g][3]) for g,n,sp,r in M if P[g]),'| creatures 60yd %d, 8yd %d, sum hp %.1f'%(sum(z<60 for z in d),n5,sum(v[2] for v in C.values())))

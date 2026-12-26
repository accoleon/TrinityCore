import sqlite3,sys
db,lab,lo,hi=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
c=sqlite3.connect(f'file:{db}/{db}.sqlite?mode=ro',uri=True)
for kid,ins,s,run in c.execute('select id,instance_id,started_ms,run_id from keystone_run').fetchall():
    M={g:(n,sp) for g,n,sp in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(kid,))}
    if not next(iter(M.values()))[0].endswith(lab): continue
    G=','.join(map(str,M))
    for t,g,sp,w,d in c.execute(f'select t,guid,spell,what,duration_ms from member_aura where run_id=? and guid in ({G}) and t between ? and ? and spell in (1239860,1239871,1241464,1241463,1309951) order by t',(run,s+lo*1000,s+hi*1000)): print('aura',round((t-s)/1000,2),M[g][1],sp,w,d)
    for g in M:
        print(M[g][1],[(round((t-s)/1000,1),round(x/100),round(y/100),round(100*h/m)) for t,x,y,h,m in c.execute('select t,x,y,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,g,s+lo*1000,s+hi*1000))][::2])
    U={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
    C={}
    for t,u,x,y,sp in c.execute('select t,unit,x,y,spell from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(run,ins,s+lo*1000,s+hi*1000)): C.setdefault(u,[]).append((round((t-s)/1000,1),round(x/100),round(y/100),sp))
    for u,v in C.items(): print(U[u],v[::3][:6])

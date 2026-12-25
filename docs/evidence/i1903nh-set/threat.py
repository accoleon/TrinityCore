import sqlite3,sys,collections
f,run,key,a,b=sys.argv[1],int(sys.argv[2]),sys.argv[3],float(sys.argv[4]),float(sys.argv[5])
c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); U={i:(n,e,l) for i,n,e,l in c.execute("select id,name,entry,low from unit")}
for k,inst,st in c.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    M={g:(n,s,r) for g,n,s,r in c.execute("select guid,name,spec,role from keystone_member where keystone_run=?",(k,))}
    if sorted(n[-2:] for n,_,_ in M.values())[0]!=key: continue
    tk=[g for g in M if M[g][2]=='tank'][0]
    t0,t1=st+a*1000,st+b*1000
    print('member auras on tank:',c.execute("select spell,what,count(*) from member_aura where guid=? and run_id=? and t<? group by 1,2 order by 3 desc limit 60",(tk,run,t1)).fetchall())
    seg=collections.defaultdict(lambda:collections.Counter())
    for t,u,tg in c.execute("select t,unit,target from creature_sample where instance_id=? and run_id=? and t between ? and ?",(inst,run,t0,t1)):
        n,e,l=U.get(tg,('?',0,0)) if tg else ('-',0,0); s=[M[g][2][:4]+str(M[g][1]) for g in M if M[g][0]==n]
        if U[u][1] in (241813,241816,245855,241808,241809,241814): seg[int((t-st)/2000)*2][s[0] if s else n]+=1
    for t in sorted(seg): print(t,dict(seg[t]))
    print('tank dmg/casts')
    for t,sp,n,am in c.execute("select (t-?)/2000*2,spell,count(*),sum(amount) from damage_done where guid=? and run_id=? and t between ? and ? group by 1,2",(st,tk,run,t0,t1)): print(t,sp,n,round(am/1e6,2),end='; ')
    print()
    for g in M: print(M[g],c.execute("select round(sum(amount)/1e6,1),count(*),count(distinct target) from damage_done where guid=? and run_id=? and t between ? and ?",(g,run,t0,t1)).fetchone())

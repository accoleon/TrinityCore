import pickle,math,sqlite3,bisect
O=pickle.load(open('/tmp/nh/logs.pkl','rb'))
def at(tr,t):
    i=bisect.bisect_left([p[0] for p in tr],t); c=tr[max(0,i-1):i+1]; return min(c,key=lambda p:abs(p[0]-t))[1:3] if c else (0,0)
T=list(range(70,170,5))
print('s        ',' '.join(f'{t:3d}' for t in T))
for r in (23351536,24953478,24460440,23320902,27677950,22537757,27648502):
    tr,party,sp=O[r]
    for p in party: print(r,' ',' '.join(f"{min(999,round(math.dist(at(tr,t+8.6),at([q[:3] for q in p],t+8.6)))):3d}" for t in T))
c=sqlite3.connect('file:/tmp/nh/ne.sqlite?mode=ro',uri=True)
for k,inst,st,rt in c.execute("select id,instance_id,started_ms,route from keystone_run where run_id=2 order by route").fetchall():
    m=c.execute("select guid,name,role from keystone_member where keystone_run=?",(k,)).fetchall(); P={}
    for g,n,ro in m: P[n,ro]=[((t-st)/1000,x/100,y/100) for t,x,y in c.execute("select t,x,y from member_sample where guid=? and run_id=2 and t between ? and ? order by t",(g,st+60000,st+180000))]
    tk=next(v for (n,ro),v in P.items() if ro=='tank')
    for (n,ro),v in P.items():
        if ro!='tank': print(rt[4:],n[-2:],ro[:4],' '.join(f"{min(999,round(math.dist(at(tk,t),at(v,t)))):3d}" for t in T))

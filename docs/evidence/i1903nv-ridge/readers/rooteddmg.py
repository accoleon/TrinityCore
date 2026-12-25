# damage a second of each member in the 6 s after Glacial Tombs land, on tombs and on everything, by role; the same member's mean over the ridge fight beside it. usage: rooteddmg.py ; ours: rooteddmg.py DB RUN
import sys,sqlite3,json,pickle,collections as C,statistics as S
T_=lambda L:'none' if not L else f"{S.median(L)/1e3:.0f}k (n {len(L)})"
A=C.defaultdict(list)
def add(ro,tomb,al,mean,first): A[ro,'on tombs'].append(tomb); A[ro,'on all'].append(al); A[ro,'mean of the fight'].append(mean); A['party','tombs each'].append(0) if False else None
P=[]; HP=[]
if len(sys.argv)<3:
    for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb')):
        U=r['U']; tb={k:v for k,v in U.items() if v['entry']==246591}; av=[v for v in U.values() if v['entry']==241869]
        if not tb: continue
        fight=[]
        st=sorted(v['ev'][0][0] for v in tb.values()); HP+=[v['ev'][0][3] for v in tb.values()]
        g=[]
        for t in st:
            if not g or t-g[-1][-1]>6: g.append([t])
            else: g[-1].append(t)
        ev=[(e[0],e[1],e[4],u['entry']) for u in U.values() for e in u['ev'] if e[0]>st[0]-20 and e[0]<st[-1]+20]; span=st[-1]-st[0]+40
        for w in g:
            t=w[0]; s=0
            for p,(sp,ro) in r['pl'].items():
                x=sum(e[1] for e in ev if e[2]==p and t<=e[0]<t+6 and e[3]==246591)/6; y=sum(e[1] for e in ev if e[2]==p and t<=e[0]<t+6)/6; m=sum(e[1] for e in ev if e[2]==p)/span
                add(ro,x,y,m,0); s+=x
            P.append(s)
else:
    d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
    for kid,inst in d.execute("select id,instance_id from keystone_run where run_id=?",(run,)).fetchall():
        tb=[(u,t,h) for u,t,h in d.execute("select c.unit,min(c.t),max(c.max_hp) from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=246591 group by 1 order by 2",(run,inst))]
        if not tb: continue
        HP+=[h for _,_,h in tb]; ids=','.join(str(u) for u,_,_ in tb); g=[]
        for u,t,h in tb:
            if not g or t-g[-1]>6000: g.append(t)
        a,b=tb[0][1]-20000,tb[-1][1]+20000; M=d.execute("select guid,role from keystone_member where keystone_run=?",(kid,)).fetchall(); mean={m:(d.execute("select sum(amount) from damage_done where run_id=? and guid=? and t between ? and ?",(run,m,a,b)).fetchone()[0] or 0)/((b-a)/1000) for m,_ in M}
        for t in g:
            s=0
            for m,ro in M:
                x,y=d.execute(f"select sum(case when target in ({ids}) then amount end),sum(amount) from damage_done where run_id=? and guid=? and t between ? and ?",(run,m,t,t+6000)).fetchone(); x=(x or 0)/6; add(ro,x,(y or 0)/6,mean[m],0); s+=x
            P.append(s)
print('tomb health',S.median(HP),'most',max(HP),'| party damage on tombs a second',T_(P))
for k,v in sorted(A.items()): print(k,T_(v),'quarters',[f"{q/1e3:.0f}k" for q in S.quantiles(v,n=4)])

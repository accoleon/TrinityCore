# damage to the boss and to all other creatures in 20 s steps from his first blow, k/s; logs and one archive. usage: both.py DB RUN
import pickle,sqlite3,sys,collections as C
R={r['run']:r for r in pickle.load(open('refs.pkl','rb'))}; N={'blood':26968381}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); rid=int(sys.argv[2]) or d.execute("select max(run_id) from keystone_run").fetchone()[0]
B=8; S=20
def show(n,b,o): print(f"{n:26s} boss "+' '.join(f"{x/S/1e3:5.0f}" for x in b)+" | others "+' '.join(f"{x/S/1e3:5.0f}" for x in o))
seen=set()
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(rid,)).fetchall():
    run=N.get(route) or int(route.split('-')[1])
    if run==27677950 or run not in R: continue
    if run not in seen:
        seen.add(run); r=R[run]; bs=[x for x in r['bosses'] if x[0]==241812][0]
        T=min(t for u in r['U'].values() if u['entry']==241812 for t,*_ in u['ev'] if bs[1]-5<=t); b=[0]*B; o=[0]*B
        for u in r['U'].values():
            for e in u['ev']:
                k=int((e[0]-T)//S)
                if 0<=k<B: (b if u['entry']==241812 else o)[k]+=e[1]
        show(f"log {run} +{r['lv']}",b,o)
    T=d.execute("select min(c.begin_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=241812",(rid,inst)).fetchone()[0]
    if not T: continue
    b=[0]*B; o=[0]*B
    for k,e,a in d.execute("select (d.t-?)/?,u.entry=241812,sum(d.amount) from damage_done d join unit u on u.id=d.target where d.run_id=? and d.instance_id=? and d.t>=? and d.t<? group by 1,2",(T,S*1000,rid,inst,T,T+B*S*1000)): (b if e else o)[k]+=a or 0
    show(f"  ours i{inst}",b,o)

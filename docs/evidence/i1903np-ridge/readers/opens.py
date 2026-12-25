# for every burst window at a stand: seconds from 'stood' to 'opened', the pack at both, and the first moment a share of 0.7 was at the tank 5 s after the stand. usage: opens.py DB RUN
import sys,sqlite3,json
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); W={}
for i,t,p,r in d.execute("select e.instance_id,(e.t-k.started_ms)/1000.0,payload,k.route from event_row e join keystone_run k on k.run_id=e.run_id and k.instance_id=e.instance_id where e.run_id=? and e.type='burst_window' order by e.t",(run,)):
    j=json.loads(p)
    if j['result']=='stood': W[i,j['window']]=(t,j)
    elif j['result'] in('opened','not_gathered','passed') and (i,j['window']) in W:
        a,b=W.pop((i,j['window'])); print(f"{r} {i} window {j['window']} stood {a:.0f} at {b['at_tank']}/{b['fighting']}+{b['undrawn']} -> {j['result']} +{t-a:.0f} s at {j['at_tank']}/{j['fighting']}+{j['undrawn']} hp {j['pack_hp']:.2f} {j['pack']}")

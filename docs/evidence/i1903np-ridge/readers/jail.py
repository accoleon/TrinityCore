# seconds the tank waits at a leg's start for its members (jail_wait .. jail_go), by reason, and whether anything fought. usage: jail.py DB RUN
import sys,sqlite3,json,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); W={}; S=C.defaultdict(list)
for i,t,p in d.execute("select e.instance_id,(e.t-k.started_ms)/1000.0,payload from event_row e join keystone_run k on k.run_id=e.run_id and k.instance_id=e.instance_id where e.run_id=? and e.feature='pull' and e.type='chain' and (payload like '%jail_%') order by e.t",(run,)):
    j=json.loads(p)
    if j['result']=='jail_wait': W.setdefault(i,(t,j))
    elif i in W:
        a,b=W.pop(i); S[b['why'],j['why']].append(t-a); print(f"{i} {a:.0f} +{t-a:.1f} {b['why']} -> {j['why']} leg {b['leg']} {b['name']} leg_yd {b['leg_yd']:.0f} party_ms {b.get('party_ms')} held {j.get('held_ms')} dealers {b['dealers']} near {b['near']}")
print({k:(len(v),round(sum(v))) for k,v in S.items()})

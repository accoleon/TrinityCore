# the pass conditions per key: Pulverize 1240280 hits on members other than the tank, deaths, the Avatar's tries, seconds over the own log; each window ends with the
# ridge Avatar's death or at 1.4 of the longest log's seconds. usage: passed.py DB RUN
import sys,sqlite3,json,pickle,statistics as S,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); K=d.execute("select id,instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall()
LG={r:(lambda b:b[-1]-b[0])(log(r,refs)['b']) for r in {k[2] for k in K}}; cap=1.4*max(LG.values()); clean=0; dead=0; first=0; R=C.defaultdict(list); hits=0
for kid,inst,route,st in K:
    x=ours(d,run,inst,route,st)
    if not x: print(route,inst,'no window'); continue
    b=x['b']; end=b[-1]; z=min(end or 1e9,b[0]+cap); sec=(end or x['now'])-b[0]
    h=[(round((t-st)/1000),n[:7],ro) for t,n,ro in d.execute("select t.t,m.name,m.role from damage_taken t join keystone_member m on m.guid=t.guid and m.keystone_run=? where t.run_id=? and t.spell=1240280 and t.t between ? and ?",(kid,run,st+b[0]*1000,st+z*1000+500))]
    o=[q for q in h if q[2]!='tank']; dd=[round(t) for t in x['dead'] if t<=z]; hits+=len(o)
    u=d.execute("select u.guid from event_row e join unit u on u.guid=json_extract(e.payload,'$.guid') where e.run_id=? and e.instance_id=? and e.feature='pull' and e.type='engaged' and json_extract(e.payload,'$.spawn_id')=12195086 limit 1",(run,inst)).fetchone()
    tr=d.execute("select count(*) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.guid=?",(run,inst,u[0])).fetchone()[0] if u else 0
    clean+=not o; dead+=len(dd); first+=bool(end) and tr==1; R[route].append(sec/LG[route] if end else 9)
    print(f"{route:13s} key {inst:2d} {sec:4.0f}s{'' if end else '+ not dead'} log {LG[route]:.0f} = {sec/LG[route]:.2f} | Pulverize on others {o} on tank {len(h)-len(o)} | deaths {dd} | Avatar tries {tr}")
print(f"keys without a hit on others {clean}/{len(K)} (hits {hits}) | deaths {dead} | Avatar on the first try {first} | median by route",{r:round(S.median(v),2) for r,v in R.items()},'| window at most',round(cap),'s')

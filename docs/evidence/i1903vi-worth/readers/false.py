# every announced hit (defensive_hit): what of its driver landed on that member within 2 s of the predicted landing, and which presses were bound to it
import sqlite3,json,sys,bisect,collections as C,statistics as S
A=C.defaultdict(list)
for f in sys.argv[1:]:
    c=sqlite3.connect(f); H=C.defaultdict(list)
    for t,g,p in c.execute('select t,guid,100.0*(health_removed+absorbed+blocked)/max_hp from damage_taken where max_hp>0 order by t'): H[g].append((t,p or 0))
    names=dict(c.execute('select distinct low,name from unit')) if 'name' in [x[1] for x in c.execute('pragma table_info(unit)')] else {}
    for t,g,p in c.execute("select t,guid,payload from event_row where type='defensive_hit'"):
        j=json.loads(p); hit=t
        v=H.get(g) or []; a=bisect.bisect_left(v,(t-j['ready_after_land_ms']-1500 if 0 else t-4000,)); L=0
        while a<len(v) and v[a][0]<=t+500: L=L+v[a][1]; a+=1
        A[j['driver_spell']].append((j['projected_pct'],j['lowest_pct'],L,j['spell'] if j['order_state']=='landed' else 0,j['order_state']))
for k,v in sorted(A.items(),key=lambda x:-len(x[1]))[:26]:
    print(k,len(v),'projected',round(S.median(x[0] for x in v)),'lowest',round(S.median(x[1] for x in v)),'landed 4 s mean',round(S.mean(x[2] for x in v)),'under 10%:',round(sum(x[2]<10 for x in v)/len(v),2),'orders cast',C.Counter(x[3] for x in v if x[3]).most_common(4))

# the snow field's joins, log or ours: at each group of creatures that enters the fight, those already fighting with their health left. usage: joins.py log | joins.py DB RUN
import sys,pickle,sqlite3,collections as C
from parts import *
SKIP={246591}
def show(name,units,dead,a,z):
    # units: key -> (first, last, entry, name, hp(t)->pct or None)
    print('##',name,f'{a:.0f} to {z:.0f}, deaths at',[round(x-a) for x in dead if a-5<=x<=z+5])
    U=sorted((u for u in units if a-6<=u[0]<=z),key=lambda u:u[0]); g=[]
    for u in U:
        if g and u[0]-g[-1][0]<=3: g[-1][1].append(u); g[-1][0]=u[0]
        else: g.append([u[0],[u],u[0]])
    peak=0
    for _,x,t in g:
        live=[u for u in U if u[0]<t-.01 and u[1]>t+.5 and u not in x]
        h=[(u[4](t),u[3][:9]) for u in live]; hs=sorted((p for p,_ in h),reverse=True)
        n=C.Counter(u[3][:16] for u in x)
        print(f"  +{t-a:4.0f} joins {len(x):2d} {dict(n)} | alive {len(live)} health {sum(hs)/100:.1f} whole [{' '.join('%d'%p for p in hs)}] | in fight {len(live)+len(x)} | group dead +{max(u[1] for u in x)-a:.0f}")
if len(sys.argv)==2:
    refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
    for run in (23320902,24460440,23351536,24953478,26968381):
        r=refs[run]; route='blood' if run==26968381 else f'log-{run}'; b=log(route,refs)['b']
        us=[]
        for k,u in r['U'].items():
            if not u['ev'] or u['name']=='Glacial Tomb' or u['entry'] in SKIP: continue
            f=min([u['ev'][0][0]]+[h[0] for h in u['hit'][:1]]); ev=u['ev']
            def hp(t,ev=ev):
                p=[e for e in ev if e[0]<=t and e[2] is not None and e[3]]; return 100*p[-1][2]/p[-1][3] if p else 100
            us.append((f,ev[-1][0],u['entry'],u['name'],hp))
        show(f'log {run}',us,[d[0] for d in r['deaths']],b[2],b[3])
else:
    d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
    for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
        x=ours(d,run,inst,route,st)
        if not x or x['b'][2] is None: print(route,inst,'no snow field'); continue
        a=x['b'][2]; z=x['b'][3] or x['now']; us=[]
        for u,en,nm,s,e in d.execute("select c.unit,u.entry,u.name,min(c.begin_ms),max(coalesce(c.end_ms,c.begin_ms)) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.guid like 'Creature%' and u.entry not in (246591) and u.name<>'Glacial Tomb' group by 1",(run,inst)):
            def hp(t,u=u):
                q=d.execute("select hp,max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t<=? order by t desc limit 1",(run,inst,u,st+t*1000)).fetchone()
                return 100*q[0]/max(1,q[1]) if q else 100
            us.append(((s-st)/1000,(e-st)/1000,en,nm,hp))
        show(f'{route} {inst}',us,x['dead'],a,z)

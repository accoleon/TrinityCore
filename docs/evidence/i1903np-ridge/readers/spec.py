# ridge and snow: damage per second of each spec (while the place lasts), ours beside the log. usage: spec.py DB:RUN...
import sys,sqlite3,pickle,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
for a in sys.argv[1:]:
    db,run=a.split(':'); run=int(run); d=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
    for i in(1,2,3):
        print('=====',db,N[i]); last=None
        for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
            if route!=last:
                r=refs[logrun(route)]; L=log(route,refs); s,z=L['b'][i],L['b'][i+1]; c=C.Counter(); T=C.Counter()
                for u in r['U'].values():
                    for e in u['ev']:
                        if s<=e[0]<z: c[r['pl'].get(e[4],('pet?',))[0]]+=e[1]; T[u['name']]+=e[1]
                print(route,'LOG',' '.join(f"{k}:{v/(z-s)/1e3:.0f}k" for k,v in sorted(c.items(),key=str)),'| share',{k:round(v/sum(T.values()),2) for k,v in T.most_common(8)}); last=route
            x=ours(d,run,inst,route,st)
            if not x or x['b'][i] is None: continue
            s=x['b'][i]; z=x['b'][i+1] or x['now']
            q=d.execute("select m.spec,sum(d.amount) from damage_done d join keystone_run k on k.run_id=d.run_id and k.instance_id=d.instance_id join keystone_member m on m.keystone_run=k.id and m.guid=d.guid where d.run_id=? and d.instance_id=? and d.t between ? and ? group by 1 order by 1",(run,inst,st+s*1000,st+z*1000)).fetchall()
            T=C.Counter(); nm=dict(d.execute("select entry,name from unit group by entry"))
            for v in x['ev']:
                if s<=v[0]<z: T[nm.get(v[2])]+=v[1]
            print('   ',inst,f"{z-s:.0f}s",' '.join(f"{k}:{v/(z-s)/1e3:.0f}k" for k,v in q),'| share',{k:round(v/max(1,sum(T.values())),2) for k,v in T.most_common(8)})

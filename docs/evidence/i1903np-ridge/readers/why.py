# the idle gaps after The Hoardmonger's death: what the tank's stand reasons, holds and gather rows say. usage: why.py DB RUN
import sys,json,collections as C,sqlite3,pickle
from parts import *
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); lim=float(sys.argv[3]) if len(sys.argv)>3 else 8
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x: continue
    for i,r in enumerate(rows(x)):
        if not r: continue
        for p,q in r['gaps']:
            if q-p<lim: continue
            print(f"\n## {route} {inst} {N[i]} {p:.0f}..{q:.0f} ({q-p:.0f}s; boss dead {x['b'][0]:.0f})")
            last=None;k=0
            for t,ft,ty,pl in d.execute("select t,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and ((feature='pull' and type in('stand_reason','chain','pull','hold','walk_plan','hold_spot','leftover','route_skip','patrol')) or (feature='lead' and type='regroup') or feature in('gate','way','route','recovery','stuck') or (feature='controller' and type in('external_wait'))) order by t",(run,inst,st+p*1000-1500,st+q*1000+500)):
                j=json.loads(pl); 
                for z in ('group','instance_id','in_combat','radius','members','party','refused','from_x','from_y','x','y','z','ms','motion','guid'): j.pop(z,None)
                key=(ft,ty,j.get('result'),j.get('why'),j.get('reason'),j.get('straggler'))
                if key==last: k+=1; continue
                if k: print(f"        x{k}")
                k=0; last=key
                print(f"  {(t-st)/1000:.1f} {ft}/{ty} "+' '.join(f"{a}={round(b,1) if isinstance(b,float) else b}" for a,b in j.items() if b not in('',None,-1))[:330])

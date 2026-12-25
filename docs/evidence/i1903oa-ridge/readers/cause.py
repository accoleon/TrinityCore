# each Pulverize hit on a member other than the tank and each death of the window: place, the last 10 s' damage by ability, whether a gather's wait point lay over 34 yd off, whether the member was rooted. usage: cause.py DB RUN
import sys,sqlite3,json,pickle,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); K=d.execute("select id,instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall()
LG={r:(lambda b:b[-1]-b[0])(log(r,refs)['b']) for r in {k[2] for k in K}}; cap=1.4*max(LG.values()); N=C.Counter()
END={'collapse_begin','collapsed','wipe','stop','draw_failed','nothing_to_gather'}
def far(inst,m,t):
    on=False; w=None
    for e,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' and t<=? order by t",(run,inst,t)):
        p=json.loads(p)
        if p['result'] in ('begin','regroup','stand_plan','stand'): on=True
        if p['result'] in END: on=False; w=None
        if 'wait_x' in p: w=(p['wait_x'],p['wait_y'])
    q=d.execute("select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(run,m,t-1500,t+1500,t)).fetchone()
    return bool(on and w and q and ((q[0]-w[0])**2+(q[1]-w[1])**2)**.5>34)
for kid,inst,route,st in K:
    x=ours(d,run,inst,route,st)
    if not x: continue
    b=x['b']; z=min(b[-1] or 1e9,b[0]+cap)
    M={n:(g,ro) for g,n,ro in d.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,))}
    H=[('hit',t,g) for t,g in d.execute("select t.t,t.guid from damage_taken t join keystone_member m on m.guid=t.guid and m.keystone_run=? where t.run_id=? and t.spell=1240280 and m.role<>'tank' and t.t between ? and ?",(kid,run,st+b[0]*1000,st+z*1000+500))]
    for g,ro in M.values():
        up=True
        for t,hp in d.execute("select t,hp from member_sample where run_id=? and guid=? and t between ? and ? order by t",(run,g,st+b[0]*1000,st+z*1000+500)):
            if up and hp==0: H.append(('death',t,g))
            up=hp>0
    R={g:(n[:9],ro) for n,(g,ro) in M.items()}
    for k,t,g in sorted(H,key=lambda h:h[1]):
        dm=C.Counter(); tick=0
        for sp,am in d.execute("select spell,damage from damage_taken where run_id=? and guid=? and t between ? and ?",(run,g,t-10000,t+200)): dm[sp]+=am
        T=sum(dm.values()) or 1; f=any(far(inst,g,t-s) for s in (1000,4000,8000)); rt=dm[1241464]>0
        N[k,'rooted' if rt else 'free','wait point far' if f else 'near or no gather']+=1
        print(f"{route:13s} {inst:2d} {(t-st)/1000-b[0]:4.0f}s {k:5s} {R[g]} rooted {rt} wait point over 34 yd {f} | {[(s,f'{100*v//T}%') for s,v in dm.most_common(4)]}")
for k,v in sorted(N.items()): print(k,v)

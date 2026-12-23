import sqlite3,collections,json,bisect,math
c=sqlite3.connect('file:no.sqlite?mode=ro',uri=True)
soak=collections.defaultdict(list)
for g,t,p in c.execute("select guid,t,payload from event where run_id=3 and subsystem='Group' and feature='controller' and payload like '%\"kind\":\"soak\"%' and payload like '%1235656%' order by t,id"):
    j=json.loads(p); soak[g].append((t,j['order_id'],j['state']))
def active(g,t):
    op={}
    for u,o,s in soak[g]:
        if u>t: break
        if s in('issued','accepted','fired'): op[o]=u
        else: op.pop(o,None)
    return bool(op)
drift={}
for g,t,p in c.execute("select guid,t,payload from event where run_id=3 and feature='avoid' and payload like '%\"what\":\"ground\"%' and payload like '%Snowdrift%' order by t"):
    drift.setdefault(g,[]).append((t,json.loads(p)))
cls=collections.Counter(); offs=collections.Counter(); inside=collections.Counter()
for g,t,p,x,y in c.execute("select guid,t,payload,x,y from event where run_id=3 and feature='avoid' and payload like '%escape_again%Snowdrift%'"):
    j=json.loads(p)
    if not active(g,t): cls['no tempest soak order']+=1; continue
    v=drift.get(g,[]); i=bisect.bisect_right([a for a,_ in v],t)-1; h=v[i][1]
    dx,dy=j['move_x']-x,j['move_y']-y; d=math.hypot(dx,dy)
    md=math.hypot(j['move_x']-h['hazard_x'],j['move_y']-h['hazard_y'])
    cls['soak order open']+=1
    inside['replacing walk ends inside the drift (<=6.5 yd of its centre)' if md<=6.5 else 'ends outside']+=1
    offs[round(md)]+=1
print(cls,inside,sorted(offs.items()))

# replay: where CircleStand puts the member in each recorded row
enc=c.execute("select id,opened_ms,ended_ms from encounter where run_id=3 and encounter_id=3208").fetchall()
party={e[0]:{r[0] for r in c.execute('select guid from encounter_player where encounter=?',(e[0],))} for e in enc}
def eof(g,t):
    for i,a,b in enc:
        if a<=t<=b+2000 and g in party[i]: return i
res=collections.Counter()
for g,t,p,x,y in c.execute("select guid,t,payload,x,y from event where run_id=3 and feature='avoid' and payload like '%escape_again%Snowdrift%'"):
    if not active(g,t): continue
    e=eof(g,t)
    if not e: res['outside encounter']+=1; continue
    j=json.loads(p)
    mx,my=j['move_x'],j['move_y']; dx,dy=mx-x,my-y; d=math.hypot(dx,dy) or 1
    cx,cy=mx+1.5*dx/d,my+1.5*dy/d
    ds={(round(h['hazard_x']),round(h['hazard_y'])) for o in party[e] for u,h in drift.get(o,[]) if t-20000<=u<=t}
    ds=[(a,b) for a,b in ds if math.hypot(a-cx,b-cy)<15.5]
    md=math.hypot(j['move_x']-j['spot_x'],0)
    h=drift[g][bisect.bisect_right([a for a,_ in drift[g]],t)-1][1]
    if math.hypot(mx-h['hazard_x'],my-h['hazard_y'])>6.5: res['walk ends outside drift (centre not recoverable)']+=1; continue
    cnt=lambda px,py:sum(math.hypot(px-a,py-b)<=7.0 for a,b in ds)
    best=min(cnt(cx+r/2*math.cos(k*math.pi/18),cy+r/2*math.sin(k*math.pi/18)) for r in range(0,18) for k in range(36))
    res['member inside 10 yd' if math.hypot(x-cx,y-cy)<=10 else 'member outside 10 yd']+=1
    res['clear spot' if best==0 else 'no clear spot: stays']+=1
    res['drifts %d'%len(ds)]+=1
print(res)

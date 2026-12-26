"""Seconds from the pull until each Stormbound Mystic is within 10 yd of the tank, ours beside the logs.
usage: stands.py logs [RUN ...] | ours ARCHIVE ...    (a Mystic is named by its place at the pull; 'never': it died or the window ended first)"""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903qz/readers'))
from lib import *
NEAR=10; SPAN=90
# spawn id -> the place it stands at, as the logs' first position
PLACES={11000460:(4818,-4869),11000470:(4859,-4864),11000481:(4903,-4860),11000452:(4620,-4899)}
def place(x,y):
    s,d=min(((s,math.hypot(x-a,y-b)) for s,(a,b) in PLACES.items()),key=lambda v:v[1]); return s if d<15 else None
R=C.defaultdict(list)
if sys.argv[1]=='logs':
    for L in sys.argv[2:] or LOGS:
        r=mc.resolve_ref(L,cache); pl=r.players(); act,ab=r.master(); P=r.positions(); tk=next(g for g,p in pl.items() if p['role']=='tank')
        my={i for i,a in act.items() if (a.get('gameID') or a.get('game_id'))==245139}
        T=P.get(f'{tk}.0') or []
        for k in P:
            if int(str(k).split('.')[0]) not in my: continue
            p=P[k]; T0=min([p[0][0]]+[r.fs(e['timestamp']) for e in r.events('Casts','Enemies',check=False) if f"{e['sourceID']}.{e.get('sourceInstance',0)}"==k])
            # log positions: (x, y) as ours with the axes turned
            sp=place(p[0][1],-p[0][2]) or place(p[0][2],-p[0][1])
            hit=None
            for z in p:
                i=bisect.bisect_left(T,[z[0]]); c=[t for t in T[max(0,i-1):i+1] if abs(t[0]-z[0])<=1.5]
                if c and min(math.hypot(z[1]-t[1],z[2]-t[2]) for t in c)<=NEAR: hit=z[0]-T0; break
            R[sp].append(('log '+L,round(T0),None if hit is None else round(hit,1),(round(p[0][1]),round(p[0][2]))))
else:
    for a in sys.argv[2:]:
        d=opendb(a); rn,=d.execute('select max(run_id) from keystone_run').fetchone(); U={u:(e,lo) for u,e,lo in d.execute('select id,entry,low from unit')}
        for k,I,st,route in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(rn,)).fetchall():
            tk,=d.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
            T=[(t,x/100,y/100) for t,x,y in d.execute('select t,x,y from member_sample where run_id=? and guid=? and t>=? order by t',(rn,tk,st))]
            cs=C.defaultdict(list)
            for t,u,x,y,hp in d.execute('select t,unit,x,y,hp from creature_sample where run_id=? and instance_id=? and t>=? order by t',(rn,I,st)):
                if U[u][0]==245139 and hp>0: cs[U[u][1]].append((t,x/100,y/100))
            seen=set()
            for t,pl in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='engaged' and t>=? order by t",(rn,I,st)).fetchall():
                j=json.loads(pl)
                if j['entry']!=245139 or j['spawn_id'] in seen: continue
                seen.add(j['spawn_id']); lo=int(j['guid'].split('-')[-1],16); hit=None
                for z in cs[lo]:
                    if z[0]<t: continue
                    i=bisect.bisect_left(T,(z[0],)); c=[q_ for q_ in T[max(0,i-1):i+1] if abs(q_[0]-z[0])<=1000]
                    if c and min(math.hypot(z[1]-q_[1],z[2]-q_[2]) for q_ in c)<=NEAR: hit=(z[0]-t)/1000; break
                R[(route,j['spawn_id'])].append((f'{I}',round((t-st)/1000),None if hit is None else round(hit,1),(round(j['x']),round(j['y']))))
for k in sorted(R,key=str):
    v=R[k]; h=sorted(x[2] if x[2] is not None else 999 for x in v)
    print(f"{k}: {len(v)} pulled, median {S.median(h)} s, all {h}")
    print('   ',v)

# offline: from our archives' last draw, the meeting point rule: predicted seconds until 0.8 of the pack is within 8 yd, at the place, where the tank stands and at the best point
import sqlite3,json,math,statistics as S,sys
VT=9.0
def share(P,U,t0=0,R=8,sh=.8):
    a=sorted(max(0,math.dist(P,u[:2])-R)/u[2] for u in U); return a[max(0,math.ceil(sh*len(a))-1)]
def rule(tank,place,U,bound,maxwalk=40):
    best=None
    for u in U:
        d=math.dist(tank,u[:2])
        k=0
        while k<=min(d,maxwalk):
            P=(tank[0]+(u[0]-tank[0])*k/max(d,.1),tank[1]+(u[1]-tank[1])*k/max(d,.1))
            if math.dist(P,place)<=bound:
                T=max(k/VT,share(P,U)); c=T+.02*math.dist(P,place)
                if best is None or c<best[0]: best=(c,T,P,k)
            k+=4
    return best
A={b:[] for b in(15,20,25,30,40)}; H=[];PL=[]
for n in('od','oh','ok'):
    d=sqlite3.connect(f'file:{n}.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for ki,inst,st,rt in d.execute("select id,instance_id,started_ms,route from keystone_run where run_id=? order by 2",(run,)).fetchall():
        tank,=d.execute('select guid from keystone_member where keystone_run=? and spec in(268,250,66,73,104,581)',(ki,)).fetchone()
        for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='chain' and t between ? and ? order by t",(run,inst,st,st+130000)).fetchall():
            j=json.loads(p)
            if j['result']!='to_place': continue
            place=(j['x'],j['y']); T=d.execute('select x/100.0,y/100.0 from member_sample where guid=? and t<=? order by t desc limit 1',(tank,t)).fetchone(); U=[]
            for u, in d.execute('select distinct c.unit from creature_combat c where c.run_id=? and c.instance_id=? and begin_ms<=? and (end_ms is null or end_ms>?)',(run,inst,t,t)).fetchall():
                q=d.execute('select x/100.0,y/100.0,t from creature_sample where instance_id=? and unit=? and t between ? and ? order by t desc limit 1',(inst,u,t-1500,t+500)).fetchone()
                if q: U.append((q[0],q[1],6.4))
            if len(U)<6: continue
            here=share(T,U); pw=math.dist(T,place)/VT; pl=max(pw,share(place,U)); 
            row=[]
            for b in A:
                r=rule(T,place,U,b); A[b].append(r[1] if r else pl); row.append(f'{b}: {r[1]:.1f}s walk {r[3]:.0f}' if r else '-')
            H.append(here); PL.append(pl)
            if n=='ok': print(inst,rt[-8:],f'{(t-st)/1000:.0f}s n{len(U)} here {here:.1f} place {pl:.1f} (walk {pw:.1f})',row)
q=lambda v:[round(x,1) for x in S.quantiles(v,n=4)]
print('here',q(H),'place',q(PL),{b:q(v) for b,v in A.items()})

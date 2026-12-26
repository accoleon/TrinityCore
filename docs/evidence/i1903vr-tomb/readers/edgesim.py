"""edgesim.py SET...: the ordered escapes of the archive planned again with the planner's costs (BotPlacePlan::CostOf: walk, late, victim, front, healer, tank), on the
grid of the rings and on the grid with the edge of the strike itself: how often the place changes, the walk each gives, and how well the port agrees with the place given."""
import sys,math,json,collections as C,statistics as st
from ev import *
from sec import at
RINGS=(2,3.5,5,7,9,12,15,19,24);Y=math.dist;ROLE={261:'melee',260:'melee',71:'melee',262:'ranged',65:'healer'}
def cost(m,x,y,shapes,pl,noted):
    w=Y((m['x'],m['y']),(x,y));c=w
    struck=any(s[3]>=0 and Y((m['x'],m['y']),s[:2])<=s[2] for s in shapes);late=False
    for X,Yy,R,T in shapes:
        ins=Y((m['x'],m['y']),(X,Yy))<=R
        if T>=0:
            run=m['v']*max(0,T-.2);f=run/w if w>run and w>.01 else 1
            if Y((m['x']+(x-m['x'])*f,m['y']+(y-m['y'])*f),(X,Yy))<=R: c+=60+(w-run)*3 if ins else 40 if struck else 1000;late|=ins
    if m['victim']:
        vx,vy,fac=m['victim'];v=Y((x,y),(vx,vy));mel=m['role'] in('melee','tank');reach=m['reach']
        if v>reach:
            pk=any(Y((x,y),p)<=reach for p in m['pack'])
            c+=(2 if pk else 10) if mel else 25
            if not pk: c+=(v-reach)*.3
    for r,p in pl:
        yd=Y((x,y),p)
        if r=='healer' or m['role']=='healer':
            k=.5 if m['role']=='healer' else 1;c+=k*(max(0,yd-18)*.6+(40 if yd>38 else 0))
        if r=='tank': c+=max(0,yd-(10 if m['role']=='melee' else 24))*.4
    return c,late
A=C.defaultdict(list)
for d in sys.argv[1:]:
    for S in base.keys(d):
        goals={}
        for t,g,f,ty,p in S['ev']:
            if ty=='order' and p.get('kind')=='place':
                if p['state'] in('issued','accepted','fired'): goals[g]=(p['spot_x'],p['spot_y'],t)
                else: goals.pop(g,None)
            if ty!='hazard' or p.get('what')!='ground' or p.get('chosen')!='ordered' or p.get('hazard_x') is None or g not in S['members']: continue
            me=at(S,g,t,2)
            if not me: continue
            role='tank' if g==S['tank'] else ROLE.get(S['members'][g][1],'melee')
            others=[(('tank' if o==S['tank'] else 'healer' if o==S['healer'] else 'x'),goals[o][:2] if o in goals and t-goals[o][2]<6 else at(S,o,t,2)) for o in S['members'] if o!=g]
            others=[o for o in others if o[1]]
            cr=[(u,at(S,u,t,1.5)) for u in S['pos'] if u not in S['members'] and S['unit'].get(u,(0,))[0] not in(246591,)]
            cr=[q for u,q in cr if q];hz=(p['hazard_x'],p['hazard_y'])
            # the victim: the creature whose distance to the place given is the logged one
            vic=min(cr,key=lambda q:abs(Y(q,(p['spot_x'],p['spot_y']))-p['victim_yd']),default=None) if p['victim_yd']>0 else None
            if vic and abs(Y(vic,(p['spot_x'],p['spot_y']))-p['victim_yd'])>1.2: vic=None
            mel=role in('melee','tank');reach=p['limit_yd'] if mel and p['limit_yd']<20 else 7.5 if mel else 42
            m=dict(x=me[0],y=me[1],v=8.5 if role=='melee' else 7.7,role=role,victim=vic and (vic[0],vic[1],0),reach=reach,pack=cr)
            T=p['cast_left_ms']/1000 if p['cast_left_ms']>=0 else -1;R=p['radius']+1.5
            if Y(me,hz)>R+1: continue
            shapes=[(hz[0],hz[1],R,T)]
            safe=lambda q:Y(q,hz)>R+2
            own=[(me[0]+math.cos(a*math.pi/12)*r,me[1]+math.sin(a*math.pi/12)*r) for r in RINGS for a in range(24)]
            if vic and mel: own+=[(vic[0]+math.cos(a*math.pi/12)*r*reach,vic[1]+math.sin(a*math.pi/12)*r*reach) for r in(.55,.9) for a in range(24)]
            b=math.atan2(me[1]-hz[1],me[0]-hz[0]);edge=[(hz[0]+math.cos(b+a*math.pi/12)*(R+2.1),hz[1]+math.sin(b+a*math.pi/12)*(R+2.1)) for a in range(-6,7)]
            pick=lambda V:min(((*cost(m,*q,shapes,others,0),q) for q in V if safe(q)),default=None)
            o,n=pick(own),pick(own+edge)
            if not o: continue
            giv=(p['spot_x'],p['spot_y']);A[p['spell']].append((Y(me,giv),Y(me,o[2]),Y(me,n[2]),max(0,R+2-Y(me,hz)),Y(o[2],n[2])>1,Y(giv,o[2]),role,o[1],n[1],p['late'],cost(m,*giv,shapes,others,0)[0]-o[0]))
print('strike | n | walk given | replanned on rings | with the edge | straight way out | share whose place moves over 1 yd | late: given, rings, edge | role: rings, edge | agreement: |given-replanned| walk median, cost of given over best median')
for k,v in sorted(A.items(),key=lambda x:-len(x[1])):
    q=lambda i:f"{st.median(r[i] for r in v):.1f}/{st.mean(r[i] for r in v):.1f}"
    print(k or 'pools and other lasting ground',len(v),q(0),q(1),q(2),q(3),round(st.mean(r[4] for r in v),2),[round(st.mean(bool(r[i]) for r in v),2) for i in(9,7,8)],{ro:(len(x),f"{st.mean(r[0] for r in x):.1f} {st.mean(r[1] for r in x):.1f} {st.mean(r[2] for r in x):.1f}") for ro in('melee','ranged','healer','tank') if (x:=[r for r in v if r[6]==ro])},f"{st.median(abs(r[0]-r[1]) for r in v):.1f} {st.median(r[10] for r in v):.1f}")

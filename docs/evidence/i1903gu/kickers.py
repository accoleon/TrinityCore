"""Interrupts on a Tender outside the stack in the references: who, how far from the tank, and where the dealers and healer stand."""
import sys; sys.path.insert(0,'/home/accoleon/.claude-personal/jobs/807c6d2c/tmp/sp')
from lib import *
import math,bisect,statistics as st
D=[];S=[]
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    if lv<21: continue
    r=ref(x); act,ab=r.master(); pl=r.players(); gid={a:v.get('gameID') for a,v in act.items()}
    tank=[p for p,i in pl.items() if i['role']=='tank'][0]
    pos=defaultdict(list)
    for q in (("DamageTaken","Friendlies"),("Casts","Friendlies"),("DamageTaken","Enemies"),("Casts","Enemies")):
        for e in r.events(*q,check=False):
            if 'x' in e:
                k=(e['sourceID'],e.get('sourceInstance') or 1) if e.get('resourceActor')==1 else (e.get('targetID'),e.get('targetInstance') or 1)
                pos[k].append((r.fs(e['timestamp']),e['x']/100,e['y']/100))
    for v in pos.values(): v.sort()
    T={k:[a[0] for a in v] for k,v in pos.items()}
    def at(k,t,w=2.5):
        i=bisect.bisect(T.get(k,[]),t); c=[pos[k][j] for j in(i-1,i) if 0<=j<len(pos.get(k,[])) and abs(pos[k][j][0]-t)<=w]
        return min(c,key=lambda a:abs(a[0]-t)) if c else None
    def ds(a,b): return math.hypot(a[1]-b[1],a[2]-b[2]) if a and b else None
    first={}
    for e in r.events("DamageTaken","Enemies",check=False):
        if gid.get(e.get('targetID'))==241814:
            k=(e['targetID'],e.get('targetInstance') or 1); first.setdefault(k,r.fs(e['timestamp']))
    for e in r.events("Interrupts","Friendlies",check=False):
        t=r.fs(e['timestamp'])
        if gid.get(e.get('targetID'))!=241814 or t>330: continue
        k=(e['targetID'],e.get('targetInstance') or 1); a,b=at(k,t),at((tank,1),t); d=ds(a,b); s=e['sourceID']; me=at((s,1),t)
        others=[ds(at((p,1),t),a) for p in pl if p not in(s,tank)]
        if d is None: continue
        D.append((d,ds(me,a),ds(me,b),s==tank,t-first.get(k,t)))
        print(x,'%6.1f'%t,'%-22s'%pl[s]['spec'],ab.get(e['abilityGameID']),'after first hit %.0f'%(t-first.get(k,t)),'Tender-tank %.0f kicker-Tender %s kicker-tank %s others-Tender %s'%(d,*(None if v is None else round(v) for v in(ds(me,a),ds(me,b))),[None if v is None else round(v) for v in others]))
far=[a for a in D if a[0]>12]; print('all',len(D),'by the tank',sum(a[3] for a in D),'| Tender over 12 yd from the tank',len(far),'kicker-Tender',st.median(a[1] for a in far if a[1] is not None),'kicker-tank',st.median(a[2] for a in far if a[2] is not None),'by the tank',sum(a[3] for a in far))

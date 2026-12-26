"""errlog.py LOG...: every gathering cast (barrel, berries) and pool stay of a stored log up to The Hoardmonger: is the user itself in a fight (it struck or was struck in the 5 s before),
how far are tank and healer, and on the trip (12 s before to 12 s after, while farther than 30 yd from the tank) whom it strikes, who strikes it, and which creature the party
had not touched before is struck first by it."""
import os,sys,re
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode=True
from track import *
from collections import defaultdict,Counter
import statistics as S
def near(s,t):
    q=min(s,key=lambda q:abs(q[0]-t),default=None); return q if q and abs(q[0]-t)<8 else None
allu=[]
import json
for rid in sys.argv[1:]:
    try:
        r=ref(rid); act,sp=r.master(); pl=r.players(); tr=m.cor.tracks(r)
        dd=list(r.events('DamageDone','Friendlies',check=False)); dt=list(r.events('DamageTaken','Friendlies',check=False))
    except Exception as e: print(rid,'ERR',str(e)[:80]); continue
    boss=min((r.fs(e['timestamp']) for e in dd if act.get(e.get('targetID'),{}).get('name')=='The Hoardmonger'),default=0)
    first={}; mine=defaultdict(list); hitme=defaultdict(list)
    pets={a:act[a].get('petOwner') for a in act if act[a].get('petOwner')}
    for e in dd:
        t=r.fs(e['timestamp']); k=(e.get('targetID'),e.get('targetInstance',0)); w=e.get('sourceID'); w=pets.get(w,w)
        if t<boss+5 and k[0] not in pl:
            if k not in first or t<first[k][0]: first[k]=(t,w)
            if w in pl and not e.get('tick'): mine[w].append((t,k,str(sp.get(e.get('abilityGameID')) or '')))
    for e in dt:
        t=r.fs(e['timestamp']); w=e.get('targetID'); k=(e.get('sourceID'),e.get('sourceInstance',0))
        if w in pl and k[0] not in pl and t<boss and k[0]!=-1: 
            hitme[w].append((t,k,bool(e.get('tick'))))
            if k not in first or t<first[k][0]: first[k]=(t,None)
    spec={p:pl[p]['spec'].split('-')[-1] for p in pl}
    tank=next((p for p in pl if spec[p] in('Blood','Protection','Guardian','Brewmaster','Vengeance')),None)
    heal=next((p for p in pl if spec[p] in('Holy','Restoration','Discipline','Mistweaver','Preservation')),None)
    uses=[]; cs=defaultdict(list)
    H=sorted([u for w in pl for u,_,_ in mine[w]]+[u for w in pl for u,_,x in hitme[w] if not x])
    def left(t):
        import bisect
        i=bisect.bisect_right(H,t); e=t
        while i<len(H) and H[i]-e<=5: e=H[i]; i+=1
        return e-t
    # a kick or another cast that deals no damage itself, and what its caster's item strikes do in that tenth of a second
    for e in r.events('Casts','Friendlies',check=False):
        w=e.get('sourceID'); t=r.fs(e['timestamp'])
        if w in pl and e.get('abilityGameID')!=1: cs[w].append((t,e['abilityGameID'],e['type'],str(sp.get(e['abilityGameID']) or '')))
    for w,ev in cs.items():
        ev.sort()
        for t,a,k,n in ev:
            if t<boss and a in(1239001,1239300) and k=='begincast' and not any(t<u<t+2.7 and kk=='begincast' for u,_,kk,_ in ev): uses.append((t,w,'berry' if a==1239001 else 'barrel'))
    for pool in('salmon458','salmon498'):
        x,y=O[pool]; best=None
        for w in pl:
            if w==tank: continue
            c=[t for t,_,_,_ in cs[w]]
            for q in tr.get(w,[]):
                if 20<q[0]<boss and math.hypot(q[1]-x,q[2]-y)<16:
                    a=max((t for t in c if t<=q[0]),default=0); b=min((t for t in c if t>q[0]),default=boss)
                    if b-a>=6 and (not best or b-a>best[0]): best=(b-a,a,w)
        if best: uses.append((best[1],best[2],'pool'))
    for t,w,what in sorted(uses):
        me=near(tr.get(w,[]),t); d=lambda o:(lambda q: math.hypot(q[1]-me[1],q[2]-me[2]) if q and me else None)(near(tr.get(o,[]),t)) if o and o!=w else 0
        fight=sum(1 for a in cs if any(t-5<=u<=t for u,_,_ in mine[a]))
        own=any(t-5<=u<=t for u,_,_ in mine[w]); struck=any(t-5<=u<=t and not tick for u,_,tick in hitme[w])
        def far(u):
            a,b=near(tr.get(w,[]),u),near(tr.get(tank,[]),u); return a and b and math.hypot(a[1]-b[1],a[2]-b[2])>30
        trip=[(u,k,n) for u,k,n in mine[w] if t-12<=u<=t+15 and far(u)]
        foll={k for u,k,_ in hitme[w] if t-12<=u<=t+15 and far(u)}
        wake={act.get(k[0],{}).get('name') for u,k,n in trip if first[k][1]==w and abs(first[k][0]-u)<.05}
        casts=Counter(n for u,_,k,n in cs[w] if t-10<=u<=t+15 and k=='cast' and far(u))
        u=dict(left=left(t),log=rid,t=round(t),spec=spec[w],what=what,party_fighting=fight,own_strikes=own,struck=struck,tank=d(tank),heal=d(heal),trip_hits=len(trip),trip_targets=len({k for _,k,_ in trip}),followers=len(foll),wakes=sorted(x or '?' for x in wake),casts=dict(casts.most_common(6)))
        allu.append(u)
        print(rid,json.dumps(u))
json.dump(allu,open('log-uses.json','w'))

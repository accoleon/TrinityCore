"""Every Effigy with at least one Spirit death in its life: position-based summoner, all Spirits' deaths, all other enemies hit after."""
from lib import *
import math
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    r=ref(x); act,ab=r.master(); pl=r.players()
    E={a for a,v in act.items() if v.get('gameID')==245567}; S={a for a,v in act.items() if v.get('gameID')==245855}
    de=r.events("DamageTaken","Enemies",check=False); ca=r.events("Casts","Enemies",check=False); dE=r.events("Deaths","Enemies",check=False)
    summ=[e for e in ca if e.get('sourceID') in S and e.get('abilityGameID')==1238760 and e['type']=='cast']
    dead={(e.get('targetInstance') or 1):e['timestamp'] for e in dE if e.get('targetID') in S}
    kill={(e.get('targetInstance') or 1):e['timestamp'] for e in dE if e.get('targetID') in E}
    spos=defaultdict(list);epos={};ev=defaultdict(list)
    for e in de:
        i=e.get('targetInstance') or 1
        if e.get('targetID') in S and 'x' in e and e.get('resourceActor')!=1: spos[i].append((e['timestamp'],e['x']/100,e['y']/100))
        if e.get('targetID') in E:
            ev[i].append((e['timestamp'],'hit'))
            if 'x' in e and e.get('resourceActor')!=1: epos.setdefault(i,(e['x']/100,e['y']/100))
    for e in ca:
        if e.get('sourceID') in E: ev[e.get('sourceInstance') or 1].append((e['timestamp'],e['type']))
    for u,v in sorted(ev.items()):
        v.sort(); last=kill.get(u,v[-1][0]); c=[e for e in summ if e['timestamp']<=v[0][0]+300]
        if not c: continue
        ts=max(e['timestamp'] for e in c); cand=[]
        for e in summ:
            if abs(e['timestamp']-ts)<3500 and e['timestamp']<=v[0][0]+300:
                i=e.get('sourceInstance') or 1; q=min(spos[i],key=lambda z:abs(z[0]-e['timestamp']),default=None)
                cand.append((i,round((v[0][0]-e['timestamp'])/1000,2),round(math.hypot(q[1]-epos[u][0],q[2]-epos[u][1]),1) if q and u in epos else None))
        between={i:round((t-ts)/1000,1) for i,t in dead.items() if ts-500<=t<=last+1500}
        if between:
            oth=[e for e in de if last<e['timestamp']<last+4000 and e.get('targetID') not in E|S]
            print(x,'+%d'%lv,'u',u,'KILLED' if u in kill else 'LEFT','life',round((last-ts)/1000,1),'last event',v[-1][1],'summoner candidates (instance, s before first event, yd)',cand,'Spirit deaths at life s',between,'other enemies still hit after',len(oth),'Spirits alive after',sorted(set(spos)-{i for i,t in dead.items() if t<=last+500}))

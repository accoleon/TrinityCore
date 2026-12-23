import sys; sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903pr/tree/docs/evidence/i1903ny/readers")
from logs import *
import collections, statistics as st
N={1242860:"Maul",1297792:"Onsl"}
res=collections.defaultdict(list)
first=True
for r,k,f in runs():
    ac,_=f.master(); ids={i for i,a in ac.items() if a.get("gameID")==246404}
    for p in pulls(f,"Nalorakk"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        casts=sorted((f.fs(e['timestamp'])-lo,N[e['abilityGameID']]) for e in f.events("Casts","Enemies",lo-1,hi) if e.get("sourceID") in ids and e["abilityGameID"] in N and e["type"]=="begincast")
        try: ev=f.events("DamageTaken","Friendlies",lo,hi)
        except BaseException as x: print(r,'no dt',x); continue
        if first and ev: print(json.dumps(ev[5]) if 'json' in globals() else ev[5]); first=False
        for t,n in casts:
            a,b=(t+3,t+7) if n=='Maul' else (t+7,t+11.5)
            by=collections.defaultdict(lambda:[0,1.0,0,0])
            for e in ev:
                if a<=f.fs(e['timestamp'])-lo<=b and e.get('abilityGameID') in (1242887,1297793) and e.get('type')=='damage':
                    x=by[e['targetID']]; x[0]+=e.get('amount',0); x[3]+=e.get('unmitigatedAmount',0)
                    if e.get('maxHitPoints'): x[2]=e['maxHitPoints']; x[1]=min(x[1],e.get('hitPoints',0)/e['maxHitPoints'])
            v=[x for x in by.values()]
            if v and any(x[2] for x in v): res[(k,n)].append((min(x[1] for x in v),max(x[0]/max(x[2],1) for x in v),len(v),t))
            elif v: res[(k,n,'amt')].append((max(x[0] for x in v),max(x[3] for x in v),len(v)))
for k,v in sorted(res.items(),key=str): print(k,len(v),[round(st.median(z),2) for z in zip(*v)],'lowest',sorted(round(x[0],2) for x in v)[:5])

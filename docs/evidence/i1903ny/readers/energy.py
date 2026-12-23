"""The bosses' energy bar in the logs: time from the pull and the value whenever a boss event carries its resources."""
from logs import *
for r,k,f in runs({26968381,26582959,27263458,27596246,24884139}):
    ac,_=f.master()
    for boss,ent in (("The Hoardmonger",241812),("Sentinel of Winter",244100),("Nalorakk",246404)):
        ids={i for i,a in ac.items() if a.get("gameID")==ent}
        for p in pulls(f,boss):
            lo,hi=p["fight_start_s"],p["fight_end_s"]; S={}
            for dt,h in (("Casts","Enemies"),("DamageTaken","Friendlies"),("DamageTaken","Enemies"),("DamageDone","Friendlies")):
                for e in f.events(dt,h,lo-1,hi):
                    a=e.get("sourceID") if e.get("resourceActor")==1 else e.get("targetID") if e.get("resourceActor")==2 else None
                    if a in ids and e.get("classResources"):
                        cr=e["classResources"][0]; S[round(f.fs(e["timestamp"])-lo,1)]=(cr.get("type"),cr["amount"],cr.get("max"))
            ts=sorted(S); out=[];last=-9
            for t in ts:
                if t-last>=2.5: out.append(f"{t:.0f}:{S[t][1]}"); last=t
            print(r,k,boss,"type/max",{(v[0],v[2]) for v in S.values()},len(S)," ".join(out[:50]))

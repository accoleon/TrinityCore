import sys; sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903pg/tree/docs/evidence/i1903ny/readers")
from logs import *
import collections, statistics as st
T=[];O=[];Tn=[];On=[]; bh={}
drops=[]
for r,k,f in runs({r for r,k in RUNS.items() if k>=22}):
    ac,_=f.master(); ids={i for i,a in ac.items() if a.get("gameID")==246404}
    for p in pulls(f,"Nalorakk"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        ev=f.events("DamageTaken","Friendlies",lo,hi)
        sw=collections.Counter(e["targetID"] for e in ev if e["abilityGameID"]==1 and e.get("sourceID") in ids); tank=max(sw,key=sw.get)
        fury=[f.fs(e['timestamp'])-lo for e in f.events("Casts","Enemies",lo-1,hi) if e["abilityGameID"]==1243011 and e['type']=='cast']
        mn=collections.defaultdict(lambda:[1,0]); seq=[]
        for e in ev:
            if e["abilityGameID"]==1243408 and e.get("maxHitPoints"):
                h=e["hitPoints"]/e["maxHitPoints"]; loss=e["amount"]/e["maxHitPoints"]; t=f.fs(e['timestamp'])-lo; w=max([i for i,x in enumerate(fury) if x<=t],default=0)
                (T if e["targetID"]==tank else O).append(h); (Tn if e["targetID"]==tank else On).append(loss)
                seq.append(("T" if e["targetID"]==tank else ac[e["targetID"]]["subType"][:2].lower())+f"{100*h:.0f}")
        pos=f.positions(); mh=[x[5] for kk,v in pos.items() if kk.split('.')[0] in map(str,ids) for x in v if lo<=x[0]<=hi]
        print(r,k,f"{hi-lo:.0f}s bossmax {max(mh)/1e6:.0f}M dps {max(mh)/(hi-lo)/1e6:.2f}M |",' '.join(seq))
q=lambda v:[round(x,2) for x in st.quantiles(v,n=10)]
print("tank health after hit deciles",q(T),"loss",q(Tn)); print("other after",q(O),"loss",q(On))

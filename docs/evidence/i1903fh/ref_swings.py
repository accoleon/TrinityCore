#!/usr/bin/env python3
import sys,glob,json; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903fh/tree/docs/evidence/i1903fh')
from collections import Counter
# all 24 stored Nalorakk windows: swings by Nalorakk on players, time in the 65 s cycle
c=Counter(); runs=0; cyc=Counter()
for f in sorted(glob.glob('/home/accoleon/wowmidnight-runtime/evidence/i1903ey/nal/ref/*.json')):
    d=json.load(open(f)); nm={a["id"]:a.get("name") or a.get("subType") for a in d["actors"]}
    t0=min(e["timestamp"] for e in d["boss"] if e.get("abilityGameID")==1242860 and e["type"]=="begincast")-5000
    end=max(e["timestamp"] for e in d["taken"]); runs+=1; r=[]
    for e in d["taken"]:
        if e.get("abilityGameID")==1 and nm.get(e.get("sourceID"))=="Nalorakk":
            t=(e["timestamp"]-t0)/1000; r.append(round(t,1)); x=(t-5)%65 if t>=5 else t-5; c[int(x//1)]+=1
    k=0
    while k*65+5 < (end-t0)/1000: cyc[k]+=1; k+=1
    print(f.split('/')[-1][:2], round((end-t0)/1000), r)
print("cycle seconds since Maul:", sorted(c.items()), "cycles started", dict(cyc))

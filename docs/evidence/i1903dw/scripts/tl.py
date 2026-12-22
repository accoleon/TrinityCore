import json,sys,glob
d=json.load(open(glob.glob(f"/home/accoleon/wowmidnight-runtime/scratch/i1903dw/ref/*{sys.argv[1]}*")[0]))
A={a["id"]:a for a in d["actors"]}
n=lambda i: (A.get(i,{}).get("name") or A.get(i,{}).get("subType","?"))[:12] if i in A else str(i)
b=[e for e in d["boss"] if e["type"] in("begincast","cast") and e.get("abilityGameID")==1242860]
t0=b[0]["timestamp"]
seen=set()
for e in sorted(d["boss"],key=lambda e:e["timestamp"]):
    t=(e["timestamp"]-t0)/1000
    if not float(sys.argv[2])<=t<=float(sys.argv[3]): continue
    print(f"{t:7.2f} {e['type']:14} {e.get('abilityGameID')} {n(e.get('sourceID'))}.{e.get('sourceInstance','')}>{n(e.get('targetID'))}.{e.get('targetInstance','')} am={e.get('amount','')} abs={e.get('absorbed','')} unm={e.get('unmitigatedAmount','')} ra={e.get('resourceActor','')} xy={e.get('x',0)/100},{e.get('y',0)/100} {'T' if e.get('tick') else ''}")

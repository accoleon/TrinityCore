from lib import *
B=pickle.load(open("work/bloodpl.pkl","rb")); D=raw("Blood"); s0=D["s0"]; A=D["actors"]
sh=[i for i,a in A.items() if a.get("subType")=="Shaman" and i in D["players"]][0]
for t0 in(1230.3,1776.5):
    for k in("Casts","Buffs"):
        print(k,[(round((e["timestamp"]-s0)/1e3-t0,2),e["type"],e["abilityGameID"],D["abil"].get(e["abilityGameID"]),A.get(e.get("sourceID"),{}).get("name")if A.get(e.get("sourceID"),{}).get("type")!="Player" else "P",e.get("maxHitPoints")) for e in B[k] if -0.3<(e["timestamp"]-s0)/1e3-t0<1.5 and (e.get("sourceID")==sh or e.get("targetID")==sh or A.get(e.get("sourceID"),{}).get("petOwner")==sh)][:14])
    print("maxhp",[(round((e["timestamp"]-s0)/1e3-t0,1),e["maxHitPoints"]) for e in B["Casts"] if e.get("sourceID")==sh and "maxHitPoints" in e and -6<(e["timestamp"]-s0)/1e3-t0<36][::4])
ap={}
for e in sorted(B["Buffs"],key=lambda e:e["timestamp"]):
    if e.get("abilityGameID")==79206 and e.get("targetID")==sh:
        t=(e["timestamp"]-s0)/1e3
        if e["type"]=="applybuff": ap=t
        elif e["type"]=="removebuff": print("SWG",round(ap,1),"lasts",round(t-ap,2),"cast-time casts",sum(1 for c in B["Casts"] if c.get("sourceID")==sh and c["type"]=="begincast" and ap<=(c["timestamp"]-s0)/1e3<=t))
for e in B["Buffs"]:
    if e.get("abilityGameID")==115834: print("shroudparty",round((e["timestamp"]-s0)/1e3,1),e["type"],A.get(e["targetID"],{}).get("subType"))

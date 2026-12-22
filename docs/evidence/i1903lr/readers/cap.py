from lib import *
B=pickle.load(open("work/bloodpl.pkl","rb")); D=raw("Blood"); s0=D["s0"]; A=D["actors"]; r=run("Blood")
for sp in(118905,51490):
    for e in sorted(B["Debuffs"],key=lambda e:e["timestamp"]):
        if e.get("abilityGameID")==sp: print(sp,round((e["timestamp"]-s0)/1e3,1),e["type"],A.get(e["targetID"],{}).get("gameID"),e.get("targetInstance"))
sh=[i for i,a in A.items() if a.get("subType")=="Shaman" and i in D["players"]][0]
for t0 in (79.9,355.0,1432.8):
    print(t0,[(round((b[0]-t0),1),b[1][0],r["abil"].get(b[2])) for b in r["begins"] if -4<b[0]-t0<5],"kicks",[round(k[0]-t0,1) for k in r["kicks"] if -4<k[0]-t0<5])
    print("  hits on shaman",[(round(h[0]-t0,1),h[1][0],h[2]) for h in r["hits"] if h[3]==sh and -4<h[0]-t0<3])

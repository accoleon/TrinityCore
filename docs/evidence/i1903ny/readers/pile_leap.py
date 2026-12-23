"""The boss's positions round each Resourceful Measures: when it leaves and lands, against the cast, the health crossing and the last cast."""
from logs import *
N={1234681:"Rav",1235125:"HEARTY",1234021:"EARTH",1235129:"BONE",1235072:"rm",1235075:"rm",1235076:"rm",1234233:"Spoil"}
D={1234681:3,1235125:3,1234021:4,1235129:4,1234233:0,1235072:1,1235075:1,1235076:1}
for r,k,f in runs():
    ac,_=f.master()
    for p in pulls(f,"The Hoardmonger"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        ids={i for i,a in ac.items() if a.get("gameID")==241812}
        pos=sorted((x[0]-lo,x[1],x[2],100*x[4]/max(1,x[5])) for i in ids for kk,v in f.positions().items() if kk.split(".")[0]==str(i) for x in v if lo-1<=x[0]<=hi)
        ev=[(f.fs(e["timestamp"])-lo,e["abilityGameID"]) for e in f.events("Casts","Enemies",lo-2,hi) if e.get("sourceID") in ids and e["abilityGameID"] in N and (e["type"]=="begincast" or e["abilityGameID"]==1234233)]
        th=iter((90,70,40))
        for i,(t,s) in enumerate(ev):
            if N[s]!="rm": continue
            h=next(th); cr=next(tt for tt,x,y,q in pos if q<=h)
            pt,ps=ev[i-1]; nt,ns=ev[i+1]
            here=[(tt,x,y) for tt,x,y,q in pos if t<=tt<=t+1]
            if not here: print(r,"no pos"); continue
            X,Y=here[0][1:]
            back=[(tt,math_d) for tt,x,y,q in pos if t-4<=tt<=t+0.2 for math_d in [((x-X)**2+(y-Y)**2)**.5]]
            far=[b for b in back if b[1]>2]
            left=None
            if far:
                X0=[ (x,y) for tt,x,y,q in pos if tt>=far[-1][0]-2][0]
            print(f"{r} th{h} cross {cr:.1f} rm {t:.1f} (cross+{t-cr:.1f}) after {N[ps]} end+{t-pt-D[ps]:.1f} begin+{t-pt:.1f} | next {N[ns]} +{nt-t:.2f} | dist to spot by t-rm:"," ".join(f"{a-t:.1f}:{b:.0f}" for a,b in back[-14:]))

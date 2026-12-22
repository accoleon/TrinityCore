from lib import *
for n in N:
    r=run(n); D=raw(n)
    us=[k for k in r["units"] if k[0]==241812]; t0=min(r["units"][k][1] for k in us); t1=r["units"][us[0]][3]
    ids={i for i,a in D["actors"].items() if a.get("gameID")==241812}
    # boss health
    hp=sorted((((e["timestamp"]-D["s0"])/1e3-t0,e.get("hitPoints",0)/max(1,e.get("maxHitPoints",1))*100,e["x"]/100,e["y"]/100) for e in D["DamageTakenE"] if e.get("targetID") in ids and "x" in e and e.get("resourceActor")==2),key=lambda z:z[0])
    def at(t):
        b=min(hp,key=lambda z:abs(z[0]-t)); return f"hp{b[1]:.0f} ({b[2]:.0f},{b[3]:.0f})"
    print("##",n,"dur",t1 and round(t1-t0,1))
    for t,k,s,c,x,y,*_ in r["casts"]:
        if k[0]==241812 and s!=1: print(f"  {t-t0:6.1f} {s} {r['abil'].get(s)} {at(t-t0)}")

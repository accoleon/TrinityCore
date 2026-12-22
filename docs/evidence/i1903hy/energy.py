import sys; sys.path.insert(0,str(__import__("pathlib").Path(__file__).resolve().parent.parent / "i1903hp"))
from dps_compare import *
import statistics as st
ref=mpc.resolve_ref("26582959", mpc.WclCache(mpc.runtime_root()/"cache"/"warcraftlogs")); sp=mpc.Spells(); lo,hi=float(sys.argv[2]),float(sys.argv[3])
C=[(ref.fs(e["timestamp"])-270.2, sp.name(e["abilityGameID"]), e["classResources"][0]["amount"], len(e["classResources"])>1) for e in ref.events("Casts",lo_s=270,hi_s=507,extra_ok=True,check=False) if e.get("sourceID")==2 and e["type"]=="cast" and e.get("classResources") and e["classResources"][0]["max"]==120]
OFFG={"Tiger's Fury","Skull Bash","Incarnation: Avatar of Ashamane","Voracious Heart of Ula'tek","Prowl","Barkskin","Survival Instincts","Shadowmeld","Potion of Recklessness","Tiger Dash"}
def stat(rows,label,T):
    r=[x for x in rows if x[1] not in OFFG]; g=[b[0]-a[0] for a,b in zip(r,r[1:])]
    print(label,"n/min %.1f"%(len(r)/T*60),"energy med",st.median(x[2] for x in r),"q10,q90",st.quantiles([x[2] for x in r],n=10)[0],st.quantiles([x[2] for x in r],n=10)[-1],"capped %.0f%%"%(100*sum(x[2]>=119 for x in r)/len(r)),"gap med %.2f"%st.median(g),"gaps>1.4: %.1f s/min"%(sum(max(0,x-1.03) for x in g)/T*60), {k:round(sum(max(0,x-1.03) for x in g if a<=x<b)/T*60,1) for k,(a,b) in {"1.03-1.3":(1.03,1.3),"1.3-1.7":(1.3,1.7),"1.7-2.5":(1.7,2.5),"2.5+":(2.5,99)}.items()})
    for n in ("Shred","Rake","Ferocious Bite","Ravage","Rip"): 
        y=[x[2] for x in r if x[1]==n]
        if y: print("   ",n,len(y)/T*60//.1/10,"energy med",st.median(y),end="")
    print()
stat([x for x in C if lo<=x[0]<=hi],"ref",min(hi,237)-lo)
c,pulls=ours(sys.argv[1],[4,5]); 
for k,t,m,o,run in pulls:
    g=next(x for x,y in m.items() if y=="Feral"); t=min(t,hi)
    if t-lo<20: continue
    r=[]
    for tt,ty,p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and type in('cast_verified','cast_unverified') order by t",(run,g,o+lo*1e3,o+t*1e3)):
        p=json.loads(p)
        if p.get("why") in mpc.NOT_CAST: continue
        r.append(((tt-o)/1e3-p.get("read_ms",300)/1e3, sp.name(p["spell"]), p.get("power_before",-1),0))
    stat(r,k,t-lo)

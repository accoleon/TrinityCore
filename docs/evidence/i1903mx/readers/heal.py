"""heal.py: the tank's damage taken and self-healing: per minute of fight and per damage taken; log | parties."""
import sys,json,collections as C,statistics as st
R="/home/accoleon/wowmidnight/stacks/active/i1903lp/tree/docs/evidence/i1903mj/readers"; sys.path.insert(0,R); sys.dont_write_bytecode=True
import ref,mj,keys
m,r=ref.fight(); pl=r.players(); t=next(i for i,p in pl.items() if p["role"]=="tank"); A,ab=r.master(); f=lambda e:r.fs(e["timestamp"])
TK=[e for e in r.events("DamageTaken") if e.get("targetID")==t and e["type"]=="damage"]; HL=[e for e in r.events("Healing") if e.get("targetID")==t]
fs=sum(b-a for a,b in keys.spans([f(e) for e in r.events("DamageDone") if e["type"]=="damage"],5))
tk=sum(e.get("amount",0) for e in TK); ta=sum(e.get("absorbed",0) for e in TK)
h=C.defaultdict(lambda:[0,0,0]);
for e in HL:
    if e["type"]=="heal": k=("self" if e["sourceID"]==t else "other",e["abilityGameID"]); h[k][0]+=e.get("amount",0);h[k][1]+=e.get("overheal",0);h[k][2]+=1
    elif e["type"]=="absorbed": k=("selfabs" if e["sourceID"]==t else "otherabs",e["abilityGameID"]); h[k][0]+=e.get("amount",0);h[k][2]+=1
mh=st.median(e["maxHitPoints"] for e in TK if e.get("maxHitPoints"))
def show(n,fs,tk,ta,h,mh):
    s=C.Counter()
    for (w,_),v in h.items(): s[w]+=v[0]
    print(f"== {n} fight {fs:.0f}s max health {mh/1e6:.2f}M | per s: health lost {tk/fs/1e3:.0f}k absorbed {ta/fs/1e3:.0f}k | self heal {s['self']/fs/1e3:.0f}k self absorb {s['selfabs']/fs/1e3:.0f}k other heal {s['other']/fs/1e3:.0f}k other absorb {s['otherabs']/fs/1e3:.0f}k | self part of taken {(s['self']+s['selfabs'])/(tk+ta):.2f}, self heal / health lost {s['self']/tk:.2f}")
    for k,v in sorted(h.items(),key=lambda x:-x[1][0])[:16]:
        if k[0][:4]=="self": print("   ",k,ab.get(k[1]),f"{v[0]/fs/1e3:.1f}k/s n/min {v[2]*60/fs:.1f} mean gross {(v[0]+v[1])/v[2]/1e3:.0f}k overheal {v[1]/max(1,v[0]+v[1]):.2f}")
show("log",fs,tk,ta,h,mh)
for P in mj.load("work/p"):
    o=keys.build(P); g=next(k for k,v in P["mem"].items() if v=="Blood"); fs=sum(b-a for a,b in o["fights"]); h=C.defaultdict(lambda:[0,0,0]); tk=ta=0; mx=[]
    gu="Player-1-%08X"%g
    for e in P["ev"]:
        d=e[4]
        if e[2]=="damage" and e[3]=="taken" and e[1]==g:
            tk+=d["health_removed"]; ta+=d["absorbed"]; mx.append(d["max_hp"])
            for x in d["absorbs"].split(","):
                if x:
                    s,v=x.split(":")[:2]; h["selfabs" if int(s) in(77535,48707,391527,207203,391519) else "otherabs",int(s)][0]+=int(v); h["selfabs" if int(s) in(77535,48707,391527,207203,391519) else "otherabs",int(s)][2]+=1
        elif e[2]=="heal" and e[3]=="done" and d.get("target_guid")==gu:
            k=("self" if e[1]==g else "other",d["spell"]); h[k][0]+=d["effective"];h[k][1]+=d["overheal"];h[k][2]+=1
    show(P["s"]+" +%d"%P["lv"],fs,tk,ta,h,st.median(mx))

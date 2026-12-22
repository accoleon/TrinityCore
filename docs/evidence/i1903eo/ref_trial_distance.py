"""Seconds from the first member within D yards of Zul'jarra's arena spawn to the first event of Loa Speaker Nanea, per logged run."""
import importlib.machinery, importlib.util, math, os, sys, glob
ROOT="/home/accoleon/wowmidnight"
L=importlib.machinery.SourceFileLoader("mpc",f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc=importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc",L));sys.modules["mpc"]=mpc;L.exec_module(mpc)
cache=mpc.WclCache(mpc.runtime_root()/"cache"/"warcraftlogs")
D=[30,40,50,60,70,80,90,100,120,140]
print("run | "+" ".join(f"{d:>5}" for d in D)+" | last trash death before Nanea")
for r in [os.path.basename(p)[:-5] for p in sorted(glob.glob(f"{ROOT}/docs/reference/mplus/den-of-nalorakk/*.json"))]:
    f=mpc.resolve_ref(r,cache)
    if len(f.record["pulls"])<3: continue
    pl=f.players();actors,_=f.master();s_end=f.record["pulls"][1]["fight_end_s"]
    npc=lambda i:actors.get(i,{}).get("gameID")
    pos=f.positions();tr=sorted((x[0],x[2],-x[1]) for k in pl for x in pos.get(f"{k}.0",[]) if x[0]>s_end)
    na=[f.fs(e["timestamp"]) for d,h in (("DamageDone","Friendlies"),("DamageTaken","Friendlies"),("Casts","Enemies")) for e in f.events(d,h,s_end,None,check=False) if 244889 in (npc(e.get("sourceID")),npc(e.get("targetID")))]
    n0=min(na)
    de=[f.fs(e["timestamp"]) for e in f.events("Deaths","Enemies",s_end,None,check=False) if f.fs(e["timestamp"])<n0]
    o=[]
    for d in D:
        t=next((t for t,x,y in tr if x>4800 and math.hypot(x-4957.34,y+4844.57)<=d),None);o.append("    -" if t is None else f"{n0-t:5.1f}")
    print(f"{r} +{f.record['mythic_level']:<2} | "+" ".join(o)+f" | {n0-max(de) if de else -1:.1f}")

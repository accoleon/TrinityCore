"""Forceful Slam 1297797 on the tank by what runs at it (own casts, aura lengths), with the health before it. usage: slamtable.py DB RUN ..."""
import sys, collections as C, statistics as S
sys.path.insert(0, "/home/accoleon/wowmidnight/stacks/active/i1903lq/tree/docs/evidence/i1903kq/readers")
from ours import load
CI,VB,IBF,DRW,DS=1241059,55233,48792,49028,49998
T=C.defaultdict(list); fb=[]; ci=[]
for a in sys.argv[1:]:
    db,run=a.split(':')
    for p in load(db,int(run),"Nalorakk",("Combat.damage","Combat.death","Combat.rotation","Combat.timeline")):
        g=next((g for g in p["who"] if p["who"][g][2] in(268,250)),None)
        if not g: continue
        sp=p["who"][g][2]; ev=[e for e in p["ev"] if e[1]==g]; die=[e[0] for e in ev if e[2]=="Combat.death" and e[3]=="died"]
        cast=C.defaultdict(list)
        for e in ev:
            if e[3]=="cast_verified": cast[e[6].get("spell")].append(e[0])
            if e[3]=="defensive" and e[6].get("spell")==115203: cast["FB"].append(e[0])
        sl=[(e[0],e[6]) for e in ev if e[3]=="taken" and e[6].get("spell")==1297797]
        up=lambda s,t,n: any(0<=t-u<=n for u in cast[s])
        ci+= [b-a for a,b in zip(cast[CI],cast[CI][1:])]
        for t,d in sl:
            purg='114556:' in (d.get("absorbs") or ""); bef=(d["hp"]+(0 if purg else d["health_removed"]))/d["max_hp"]
            dead=any(0<=q-t<1 for q in die) or purg
            sh=sum(int(x.split(':')[1]) for x in (d.get("absorbs") or "").split(',') if x.split(':')[0] in("77535",))
            run_=("CI" if up(CI,t,8) else "-")+("+FB" if up("FB",t,15) else "") if sp==268 else "+".join(n for n,s,l in(("VB",VB,14),("IBF",IBF,8),("DRW",DRW,14)) if up(s,t,l)) or "-"
            T[(sp,run_)].append((dead,bef,sh/1e6))
        for t in cast["FB"]:
            nx=min([u-t for u,_ in sl if u>=t] or [99]); fb.append((round(nx),up(CI,t,3) or up(CI,t+nx,8)))
for k,v in sorted(T.items()): print(k,"n",len(v),"killed or Purgatory",sum(x[0] for x in v),"health before median %.0f%% lowest %.0f%%"%(100*S.median(x[1] for x in v),100*min(x[1] for x in v)),"Blood Shield %.2fM"%S.median(x[2] for x in v))
print("Fortifying Brew: s to the next Slam, Celestial Infusion at it:",C.Counter(b for a,b in fb if a<=15), C.Counter(min(a,16) for a,b in fb))
if ci: print("CI interval s: min %.0f tenth %.0f median %.0f"%(min(ci),sorted(ci)[len(ci)//10],S.median(ci)))

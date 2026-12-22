"""Every Forceful Slam 1297797 on a tank: health before, hit, parts, own casts before it, Echoes stopped in the 40 s before, damage of the 8 s before, next Vampiric/brews. usage: slamdeaths.py DB RUN [all]"""
import sys, json, collections as C, statistics as S
sys.path.insert(0, "/home/accoleon/wowmidnight/stacks/active/i1903lq/tree/docs/evidence/i1903kq/readers")
from ours import load
IDS={115203:"FortBrew",1241059:"CelInf",119582:"Purify",322101:"ExpelHarm",132578:"Niuzao",115399:"BlackOx",48792:"IBF",55233:"VampBlood",48707:"AMS",49028:"DRW",49998:"DeathStrike",49039:"Lichborne",194679:"RuneTap",48743:"DeathPact",195182:"Marrow",195292:"Caress",51052:"AMZ"}
al=len(sys.argv)>3
rows=[]
for p in load(sys.argv[1],int(sys.argv[2]),"Nalorakk",("Combat.damage","Combat.death","Combat.rotation","Combat.heal")):
    g=next((g for g in p["who"] if p["who"][g][2] in(268,250)),None)
    if not g: continue
    ev=[e for e in p["ev"] if e[1]==g]
    die=[e[0] for e in ev if e[2]=="Combat.death" and e[3]=="died"]
    cast=[(e[0],e[6].get("spell")) for e in ev if e[2]=="Combat.rotation" and e[3]=="cast_verified"]
    for i,(t,_,k,ty,x,y,d) in enumerate(ev):
        if k!="Combat.damage" or ty!="taken" or d.get("spell")!=1297797: continue
        dead=any(0<=q-t<1 for q in die) or d.get("killed")
        bef=d["hp"]+d["damage"]; mx=d["max_hp"]
        lastany={}
        for u,s in cast:
            if u<=t and s in IDS and IDS[s] not in("Marrow","Caress"): lastany[IDS[s]]=round(t-u,1)
        ech=sum(1 for e in ev if e[2]=="Combat.damage" and e[3]=="taken" and e[6].get("spell")==1243408 and t-40<=e[0]<=t)
        rows.append((dead,p["who"][g][2],bef/mx,(d["damage"])/mx,d.get("overkill",0)/mx))
        if dead or al: print(p["tag"],round(t),"DEAD" if dead else "ok", "before %.0f%% of %.2fM hit %.2fM ok %.2fM orig %.2fM"%(100*bef/mx,mx/1e6,d["damage"]/1e6,d.get("overkill",0)/1e6,d["original"]/1e6),d.get("absorbs"),"bl",d.get("blocked"),"echo",ech,{a:b for a,b in sorted(lastany.items(),key=lambda q:q[1]) if b<60 or a in("FortBrew","IBF")})
for sp in (268,250):
    q=[r for r in rows if r[1]==sp]
    if q: print(sp,"n",len(q),"dead",sum(r[0] for r in q),"before median",S.median(r[2] for r in q),"hit",S.median(r[3] for r in q),"max",max(r[3] for r in q), "before<60%:",sum(r[2]<.6 for r in q))

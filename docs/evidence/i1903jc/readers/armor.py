"""armor.py: share of the unmitigated hit that reached each class (absorbed included), median, in the stored kills; Onslaught divided by the 0.2 the barrier leaves."""
import json,glob,collections as C,statistics as S
AR={"Warrior":"plate","Paladin":"plate","DeathKnight":"plate","Hunter":"mail","Shaman":"mail","Evoker":"mail","Druid":"leather","Rogue":"leather","Monk":"leather","DemonHunter":"leather","Mage":"cloth","Priest":"cloth","Warlock":"cloth"}
R=C.defaultdict(list)
for f in glob.glob("ref/*.json"):
    d=json.load(open(f)); sp={s["actor_id"]:s for s in d["specs"]}
    for e in d["taken"]:
        if e["type"]!="damage" or e["abilityGameID"] not in(1297793,1242887,1243408,1297797) or e.get("targetID") not in sp or not e.get("unmitigatedAmount"): continue
        s=sp[e["targetID"]]; v=(e.get("amount",0)+(e.get("absorbed")or 0)+(e.get("overkill") or 0))/e["unmitigatedAmount"]
        if e["abilityGameID"]==1297793:
            if v>.35: continue
            v/=.2
        R[e["abilityGameID"],"tank" if s["role"]=="tank" else AR[s["spec"].split("-")[0]]].append(v)
for k,v in sorted(R.items()): 
    if len(v)>3: q=S.quantiles(v,n=10); print(k,"n",len(v),"p10 %.2f med %.2f p90 %.2f"%(q[0],S.median(v),q[8]))

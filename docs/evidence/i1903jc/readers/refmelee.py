"""refmelee.py [MINKEY]: the references' melee dealers around each Overwhelming Onslaught, seconds from its cast start: casts at an enemy per member and second, yards from Nalorakk (median), share inside 9 yd."""
import sys,json,glob,math,collections as C,statistics as S
sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903jc/tree/docs/evidence/i1903dw/scripts")
from echo import load
mk=int(sys.argv[1]) if len(sys.argv)>1 else 15
MEL=("Arms","Fury","Feral","Outlaw","Assassination","Subtlety","Havoc","Retribution","Enhancement","Unholy","Frost","Windwalker","Survival")
N=C.Counter();D=C.defaultdict(list);M=0;cov=C.Counter();files=0
for f in sorted(glob.glob("ref/*.json")):
    if int(f[4:6])<mk: continue
    d,P,at,ev,echoes,fur=load(f); files+=1
    ids={a["id"]:a.get("gameID") for a in d["actors"]}; typ={a["id"]:a["type"] for a in d["actors"]}
    mel=[s["actor_id"] for s in d["specs"] if s["role"]=="dps" and s["spec"].split("-")[-1] in MEL and not(s["spec"].startswith("Mage"))]
    boss={}
    for e in ev:
        if e.get("x") and e.get("resourceActor")==1 and ids.get(e["sourceID"])==246404: boss[e["timestamp"]]=(e["x"]/100,e["y"]/100)
    if not boss: continue
    st=sorted(e["timestamp"] for e in d["boss"] if e.get("abilityGameID")==1297792 and e["type"]=="begincast")
    for s in st:
        for p in mel:
            M+=1
            for e in d["pcast"]:
                if e["type"]=="cast" and e["sourceID"]==p and e.get("targetID",-1)>0 and typ.get(e["targetID"])=="NPC" and -5000<=e["timestamp"]-s<16000: N[(e["timestamp"]-s)//1000]+=1
            for q in range(-5,16):
                t=s+q*1000+500; c=min(boss,key=lambda u:abs(u-t)); a=at(p,t)
                if a and abs(c-t)<4000: D[q].append(math.dist(a[:2],boss[c][:2]))
print("files",files,"member-Onslaughts",M)
for q in range(-5,16): print(f"{q:>3}s casts {N[q]/max(1,M):.2f} yd {S.median(D[q]) if D[q] else -1:.1f} in9 {sum(x<9 for x in D[q])/max(1,len(D[q])):.2f} n {len(D[q])}")

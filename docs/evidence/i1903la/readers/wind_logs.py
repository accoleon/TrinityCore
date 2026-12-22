"""wind_logs.py LOGDIR: Harsh Winds 1252825 in the seven logs whatever its source is (damage and debuffs), and the other damage on players that no creature deals."""
import sys,glob,pickle,collections as C,statistics as S
for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl")):
    D=pickle.load(open(p,"rb")); A=D["actors"]; P=D["players"]; s0=D["s0"]
    h=[e for e in D["DamageTakenF"] if e["abilityGameID"]==1252825 and e["type"]=="damage" and e["targetID"] in P]
    b=[e for e in D["DebuffsF"] if e["abilityGameID"]==1252825]
    print(D["name"],"Harsh Winds ticks",len(h),"sources","the player hit" if h and all(e.get("sourceID")==e["targetID"] for e in h) else "-","before mitigation",dict(C.Counter(round((e.get("unmitigatedAmount") or 0)/1e3) for e in h).most_common(3)),
      "health lost M",round(sum(e.get("amount",0) for e in h)/1e6,2),"debuff events",len(b),"by player",sorted(C.Counter(e["targetID"] for e in h).values(),reverse=True))
    t=sorted((e["timestamp"]-s0)/1e3 for e in h); w=[]
    for x in t:
        if w and x-w[-1][1]<6: w[-1][1]=x; w[-1][2]+=1
        else: w.append([x,x,1])
    print("   winds (begin, last tick, ticks)",[(round(a,1),round(z,1),n) for a,z,n in w])
    o=C.Counter(); 
    for e in D["DamageTakenF"]:
        a=A.get(e.get("sourceID")) or {}
        if e["type"]=="damage" and e["targetID"] in P and not(a.get("type")=="NPC" and not a.get("petOwner")): o[D["abil"].get(e["abilityGameID"]),e["abilityGameID"],a.get("type")]+=1
    print("   other sources",o.most_common(9))

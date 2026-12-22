from echo import *
# per player: distance to the nearest settled Echo, outside Fury; per role; drops: distance from Nalorakk and from the nearest other player
H=collections.defaultdict(list); dropB=[];dropO=[];ee=[]
tank={"Brewmaster","Protection","Guardian","Blood","Vengeance"};heal={"Restoration","Holy","Discipline","Mistweaver","Preservation"}
marks=collections.Counter()
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    role={}
    for p in d["specs"] or []:
        pass
    ref=json.load(open(glob.glob(f"/home/accoleon/wowmidnight/docs/reference/wcl/12825*{d['code']}*.json")[0] if glob.glob(f"/home/accoleon/wowmidnight/docs/reference/wcl/12825*{d['code']}*.json") else "/home/accoleon/wowmidnight/docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk.json"))
    cls={a["id"]:a["subType"] for a in d["actors"] if a["type"]=="Player"}
    byc={}
    for p in ref["players"]:
        sp=p.get("spec",""); c=(p.get("class") or sp).split("-")[0]; byc.setdefault(c,[]).append(sp)
    for a in P:
        s=byc.get(cls.get(a),["?"]); s=s[0].split("-")[-1]
        role[a]="tank" if s in tank else "healer" if s in heal else "dps"
    for e in ev:
        if e.get("abilityGameID")==1242869 and e["type"]=="applydebuff": marks[role.get(e["targetID"],"?")]+=1
    boss=[(e["timestamp"],W(e)) for e in ev if e.get("x") and e.get("resourceActor")==1 and e["type"]=="cast" and e.get("abilityGameID") in(1242860,1297792,1297797,1243569)]
    for E in echoes.values():
        if not E["pos"]: continue
        b=min(boss,key=lambda q:abs(q[0]-E["t"])); 
        dropB.append(math.dist(b[1],E["pos"]))
        o=[math.dist(at(a,E["t"]),E["pos"]) for a in P if a!=E["bearer"] and at(a,E["t"])]
        if o: dropO.append(min(o))
    t=min(E["t"] for E in echoes.values())
    while t<d["win"][1]:
        if not any(x<=t<=y+500 for x,y in fur):
            L=[E["pos"] for E in echoes.values() if E["pos"] and E["t"]+2500<=t<E["end"]]
            for a in P:
                p=at(a,t,700)
                if p and L: H[role.get(a,"?")].append(min(math.dist(p,q) for q in L))
        t+=250
q=lambda v:[round(x,1) for x in (min(v),*st.quantiles(v,n=20)[0:1],*st.quantiles(v,n=4))]
print("marks per role",dict(marks))
for r,v in H.items(): print(r,"nearest-Echo yd min/p5/q1/median/q3",q(v),"n",len(v),"below 3/5/7.5/9.5 yd: %s"%[f"{100*sum(x<k for x in v)/len(v):.1f}%" for k in(3,5,7.5,9.5)])
print("drop: yd from Nalorakk",q(dropB)," yd to the nearest other player",q(dropO),"n",len(dropO), "nearest other <8: %d"%sum(x<8 for x in dropO))

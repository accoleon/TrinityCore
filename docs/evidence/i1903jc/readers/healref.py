"""healref.py READERS DB RUN REFDIR: the healer over the fight: casts a minute, group cooldowns a fight, mana at the end; Restoration Shaman kills at +18 to +25 beside our first pulls."""
import sys,json,glob,sqlite3,collections as C
sys.path.insert(0,sys.argv[1]); from ours import load,role
G={108280:"Healing Tide",98008:"Spirit Link",97462:"Rallying Cry",108271:"Astral Shift",1064:"Chain Heal",61295:"Riptide",77472:"Healing Wave",8004:"Healing Surge",73685:"Unleash Life",5394:"HS Totem",1267068:"Stormstream",444995:"Surging Totem"}
for f in sorted(glob.glob(sys.argv[4]+"/*.json")):
    d=json.load(open(f)); a,b=d["win"]; s=(b-a)/1000
    if d["key"]<18: continue
    h=[x["actor_id"] for x in d["specs"] if x["spec"]=="Shaman-Restoration"]
    n=C.Counter(e["abilityGameID"] for e in d["pcast"] if e["type"]=="cast" and (e["sourceID"] in h or e["abilityGameID"]==97462))
    m=[[r for r in e.get("classResources",[]) if r.get("type")==0] for e in d["pcast"]+d["heal"] if e["sourceID"] in h and e.get("classResources")]
    m=[r[0]["amount"]*100/r[0]["max"] for r in m if r]
    if h: print("+%d %.0f s"%(d["key"],s),{G[k]:n[k] for k in list(G)[:4]},{G[k]:round(n[k]/s*60,1) for k in list(G)[4:]},"mana %s"%([round(m[0]),round(m[-1])] if m else "-"))
c=sqlite3.connect(f"file:{sys.argv[2]}?mode=ro",uri=True); seen=set()
for p in load(sys.argv[2],int(sys.argv[3]),"Nalorakk",("Combat.cooldown","Combat.rotation","Group.pull")):
    if p["tag"] in seen: continue
    seen.add(p["tag"]); e=min([p["len"]]+[d[1] for d in p["deaths"] if role(p,d[0])=="Resto"]); n=C.Counter(); mana=[]
    for t,g,f,ty,x,y,d in p["ev"]:
        if not 0<=t<=e: continue
        if d.get("healer_mana_pct") is not None: mana.append(d["healer_mana_pct"])
        if f=="Combat.rotation" and ty in ("cast_unverified","cast_verified") and (role(p,g)=="Resto" or d.get("spell")==97462): n[d.get("spell")]+=1
    print(p["tag"],p["result"],"%.0f s"%e,{G[k]:n[k] for k in list(G)[:4]},{G[k]:round(n[k]/e*60,1) for k in list(G)[4:]},"mana",[round(mana[0]),round(mana[-1])] if mana else "-")

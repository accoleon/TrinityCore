import json,glob,collections as C
W="/home/accoleon/wowmidnight-runtime/evidence/i1903jc/work/ref/"
names={"118038":"DbtS","386208":"DefStance","190456":"IgnorePain","1966":"Feint","31224":"Cloak","5277":"Evasion","22812":"Barkskin","61336":"SI","5487":"Bear","108271":"Astral","871":"SW","97463":"Rally","23920":"SpellRefl","145629":"AMZ","81782":"Barrier","198589":"Blur","212800":"Blur"}
for f in sorted(glob.glob(W+"*.json")):
    d=json.load(open(f)); 
    if d["key"]<18: continue
    sp={s["actor_id"]:s for s in d["specs"]}
    for e in d["taken"]:
        if e.get("type")!="damage" or e.get("targetID") not in sp or e["abilityGameID"]!=1242887 or not e.get("unmitigatedAmount"): continue
        s=sp[e["targetID"]]["spec"]
        if s in("Warrior-Arms","Rogue-Outlaw","Rogue-Subtlety","Druid-Feral","Shaman-Restoration"):
            t=e.get("amount",0)+(e.get("absorbed") or 0); b=e.get("buffs","").strip(".").split(".")
            print(s,d["key"],"%.2f"%(t/e["unmitigatedAmount"]),[names[x] for x in b if x in names])

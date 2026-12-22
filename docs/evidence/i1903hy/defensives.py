"""defensives of reference Ferals at The Hoardmonger against bellow hits and throws"""
import sys; sys.path.insert(0,str(__import__("pathlib").Path(__file__).resolve().parent.parent / "i1903hp"))
from dps_compare import *
cache=mpc.WclCache(mpc.runtime_root()/"cache"/"warcraftlogs"); sp=mpc.Spells()
DEF={22812:"Barkskin",61336:"SurvInst",22842:"FrenzReg",5487:"Bear",58984:"Shadowmeld",106839:"SkullBash",768:"Cat"}
for x in("26582959","27351116","22770889"):
    ref=mpc.resolve_ref(x,cache); p=next(p for p in json.loads((ROOT/f"docs/reference/mplus/den-of-nalorakk/{x}.json").read_text())["pulls"] if p["wow_encounter_id"]==3207); lo,hi=p["fight_start_s"],p["fight_end_s"]
    f=next(a for a,v in ref.players().items() if "Feral" in v["spec"]); F=lambda e: round(ref.fs(e["timestamp"])-lo,1)
    ev=[]; last={}
    for e in ref.events("DamageTaken",lo_s=lo,hi_s=hi):
        if e["targetID"]==f and e["abilityGameID"] in(1234681,1235125,1234734,1234846) and not e.get("tick"):
            ev.append((F(e),"  <-- "+sp.name(e["abilityGameID"]),f'{(e.get("amount",0)+e.get("absorbed",0))//1000}k hp after {100*e.get("hitPoints",0)//max(1,e.get("maxHitPoints",1))}%'))
    for e in ref.events("Casts",lo_s=lo,hi_s=hi):
        if e.get("sourceID")==f and e["type"]=="cast" and e["abilityGameID"] in DEF and last.get(e["abilityGameID"])!=F(e): last[e["abilityGameID"]]=F(e); ev.append((F(e),DEF[e["abilityGameID"]],f'{100*e.get("hitPoints",0)//max(1,e.get("maxHitPoints",1))}%'))
    print("==",x,round(hi-lo)); print("; ".join(f"{a} {b} {c}" for a,b,c in sorted(ev)))
c,pulls=ours(sys.argv[1],[4,5]); H=[]
for k,t,m,o,run in pulls:
    g=next(x for x,y in m.items() if y=="Feral")
    fr=[(tt-o)/1e3 for tt,p in c.execute("select t,payload from event where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ?",(run,g,o,o+t*1e3)) if json.loads(p)["spell"]==22842]
    h=[((tt-o)/1e3,json.loads(p)) for tt,p in c.execute("select t,payload from event where run_id=? and guid=? and type='done' and t between ? and ?",(run,g,o,o+t*1e3))]; h=[(a,p) for a,p in h if p.get("spell")==22842]
    H+=[sum(p["effective"]+p.get("overheal",0) for a,p in h if x-.6<a<x+5) for x in fr]; print(k,round(t),"FR at",[round(x) for x in fr],end="; ")
import statistics as st
print("\nFR heal incl. overheal k:",sorted(round(x/1e3) for x in H))

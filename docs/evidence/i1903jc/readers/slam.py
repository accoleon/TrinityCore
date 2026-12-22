"""slam.py READERS DB RUN REFDIR: each Forceful Slam 1297797 on the tank: unmitigated, share taken, armor, its own defensives, ours then the stored kills."""
import sys,json,glob,collections as C,statistics as S
sys.path.insert(0,sys.argv[1])
from ours import load,role
sh=[]
for p in load(sys.argv[2],int(sys.argv[3]),"Nalorakk",("Combat.damage",)):
    for t,g,f,ty,x,y,d in p["ev"]:
        if ty=="taken" and d.get("spell")==1297797 and role(p,g)=="Brew":
            o=d.get("original") or 1; tot=(d.get("damage") or 0)+(d.get("absorbed") or 0); sh.append(tot/o)
            print(p["tag"],round(t),"orig %dk taken %dk share %.2f stagger %dk absorbs %s armor %s auras %s"%(o/1e3,tot/1e3,tot/o,(d.get("staggered") or 0)/1e3,d.get("absorbs"),d.get("armor"),d.get("taken_auras")))
print("median share",S.median(sh))
R=C.defaultdict(list)
for f in sorted(glob.glob(sys.argv[4]+"/*.json")):
    d=json.load(open(f)); tank={s["actor_id"]:s["spec"] for s in d["specs"] if s["role"]=="tank"}
    for e in d["taken"]:
        if e["type"]=="damage" and e["abilityGameID"]==1297797 and e.get("targetID") in tank and e.get("unmitigatedAmount"):
            v=(e.get("amount",0)+(e.get("absorbed") or 0))/e["unmitigatedAmount"]; R[tank[e["targetID"]]].append((round(v,2),d["key"],e.get("buffs","")))
for k,v in R.items(): print(k,S.median(x[0] for x in v),v[:12])

import sys,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nd/tree/docs/evidence/i1903mj/readers'); sys.argv=['x']
import ref
m,r=ref.fight(); pl=r.players(); g=next(i for i,p in pl.items() if p['spec']=='Paladin-Holy')
J=[e for e in r.events("DamageDone") if e.get("sourceID")==g and e["type"]=="damage" and e["abilityGameID"] in(275773,1241413)]
c=[e for e in r.events("Casts") if e.get("sourceID")==g and e["type"]=="cast" and e["abilityGameID"] in(275773,1241413)]
B=[(e["timestamp"],e["type"],e.get("stack")) for e in r.events("Buffs") if e.get("targetID")==g and e["abilityGameID"]==54149]
A=[e for e in r.events("Healing") if e["type"]=="absorbed" and e["abilityGameID"]==414019]
D=C.defaultdict(list)
for i,e in enumerate(c):
    t=e["timestamp"]; k=(e.get("targetID"),e.get("targetInstance",0))
    nxt=min([x["timestamp"] for x in c if x["timestamp"]>t and (x.get("targetID"),x.get("targetInstance",0))==k]+[t+15000])
    prev=max([x["timestamp"] for x in c if x["timestamp"]<t and (x.get("targetID"),x.get("targetInstance",0))==k]+[0])
    hit=[x for x in J if t<=x["timestamp"]<t+1500 and (x["targetID"],x.get("targetInstance",0))==k]
    ab=[a["amount"] for a in A if (a.get("attackerID"),a.get("attackerInstance",0))==k and (hit[0]["timestamp"] if hit else t)<=a["timestamp"]<nxt]
    inf=any(b[1].startswith("remove") and abs(b[0]-t)<100 for b in B)
    if hit and ab and t-prev>15000: D[(inf,hit[0].get("hitType")==2)].append(round(sum(ab)/1e3))
for k,v in sorted(D.items()): print("infusion spent %s, Judgment critical %s"%k,sorted(v))

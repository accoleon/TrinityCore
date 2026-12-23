import sys,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nd/tree/docs/evidence/i1903mj/readers'); sys.argv=['x']
import ref
m,r=ref.fight(); A,_=r.master(); pl=r.players(); D=C.defaultdict(list); one=None
T=[e for e in r.events("DamageTaken") if e["type"]=="damage"]
for e in r.events("Healing"):
    if e["type"]=="absorbed" and e["abilityGameID"]==414019:
        one=one or e; a=A.get(e.get("attackerID"),{})
        h=[x for x in T if x.get("targetID")==e["targetID"] and x["timestamp"]==e["timestamp"] and x.get("sourceID")==e.get("attackerID")]
        D[(a.get("gameID"),a.get("name"),e.get("extraAbilityGameID"))].append((round(e["amount"]/1e3),pl[e["targetID"]]["spec"][:14],[(x.get("unmitigatedAmount"),x.get("mitigated"),x.get("amount"),x.get("absorbed"),x.get("buffs","")[:0]) for x in h][:1]))
print(one)
for k,v in D.items(): print(k,sorted(v,key=lambda z:z[0]))

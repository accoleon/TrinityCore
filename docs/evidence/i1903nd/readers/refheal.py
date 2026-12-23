"""refheal.py: the logged run's heals with overheal, absorbs and casts as refheal.json, by specialization (uv run --with click)."""
import sys,json,collections as C
sys.argv=['x']; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nd/tree/docs/evidence/i1903mj/readers')
import ref
m,r=ref.fight(); pl=r.players(); A,_=r.master(); own=r.owner(); f=lambda e: round(r.fs(e["timestamp"])-ref.OFF,3); sp={i:p["spec"].split("-")[1] for i,p in pl.items()}
who=lambda i: sp.get(i) or sp.get(own.get(i))
h=[]; ab=[]
for e in r.events("Healing"):
    s=who(e.get("sourceID"))
    if not s: continue
    if e["type"]=="heal": h.append([f(e),s,sp.get(e.get("targetID")),e["abilityGameID"],e.get("amount",0),e.get("overheal",0),e.get("absorbed",0),e.get("hitType"),e.get("hitPoints"),e.get("maxHitPoints"),bool(e.get("tick"))])
    elif e["type"]=="absorbed": ab.append([f(e),s,sp.get(e.get("targetID")),e["abilityGameID"],e.get("amount",0)])
ty=C.Counter(e["type"] for e in r.events("Healing")); print(ty)
c=[[f(e),sp[e["sourceID"]],e["abilityGameID"],e["type"],sp.get(e.get("targetID")),(e.get("classResources") or [{}])] for e in r.events("Casts") if e.get("sourceID") in pl]
dt=[]
for nm in ("Resources","Buffs","Debuffs"):
    try: print(nm,len(list(r.events(nm))))
    except Exception as x: print(nm,'ERR',str(x)[:200])
json.dump(dict(heal=h,absorb=ab,casts=c),open('refheal.json','w')); print(len(h),len(ab),c[500])
names={}
print([k for k in r.__dict__][:30])

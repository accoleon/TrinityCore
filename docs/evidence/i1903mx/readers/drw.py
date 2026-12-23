import sys,json,collections as C,statistics as st,bisect
R="/home/accoleon/wowmidnight/stacks/active/i1903lp/tree/docs/evidence/i1903mj/readers"; sys.path.insert(0,R); sys.dont_write_bytecode=True
import ref,mj,pickle
m,r=ref.fight(); pl=r.players(); t=next(i for i,p in pl.items() if p["role"]=="tank"); A,ab=r.master(); own=r.owner()
W=C.defaultdict(list)
for e in r.events("DamageDone"):
    if e["type"]=="damage" and own.get(e["sourceID"])==t and A[e["sourceID"]].get("gameID")==27893: W[e.get("sourceInstance")].append((r.fs(e["timestamp"]),e["abilityGameID"],f'{e["targetID"]}.{e.get("targetInstance",0)}',bool(e.get("tick")),e["amount"]))
print("instances",len(W)); life=[];tail=[];n=[]
for k,v in W.items():
    h=[x[0] for x in v if x[1]!=55078]; p=[x[0] for x in v if x[1]==55078]
    if h: life.append(max(h)-min(h)); n.append(len(p)); 
    if h and p: tail.append(max(p)-max(h))
q=lambda v:[round(x,1) for x in st.quantiles(v,n=10)]
print("life by strikes",q(life),"plague after the last strike",q(tail),"max",max(tail),"ticks per weapon",q(n))
# tick spacing per weapon, target
gap=[];
for k,v in W.items():
    T=C.defaultdict(list)
    for x in v:
        if x[1]==55078:T[x[2]].append(x[0])
    for z in T.values(): gap+=[b-a for a,b in zip(z,z[1:])]
print("tick gap",q(gap), "white",sum(1 for v in W.values() for x in v if x[1]==1))
st_=C.Counter(e.get("stack") for e in r.events("Buffs") if e.get("targetID")==t and e["abilityGameID"]==1264407 and e["type"]=="applybuffstack"); print("DoM stacks",st_)
# mean weapon count while in combat from stacks
cur=0;last=None;acc=C.Counter()
for e in r.events("Buffs"):
    if e.get("targetID")!=t or e["abilityGameID"]!=1264407: continue
    x=r.fs(e["timestamp"])
    if last is not None: acc[cur]+=x-last
    last=x; cur={"applybuff":1,"applybuffstack":e.get("stack"),"removebuff":0,"removebuffstack":e.get("stack")}.get(e["type"],cur)
print("seconds at stacks",{k:round(v) for k,v in acc.items()})
# per rune: count spawns by casts
c=C.Counter(e["abilityGameID"] for e in r.events("Casts") if e["type"]=="cast" and e["sourceID"]==t); print("casts",c.most_common(40))
rune=C.Counter()
for e in r.events("Casts"):
    if e["type"]=="cast" and e["sourceID"]==t:
        for x in e.get("classResources",[]):
            if x.get("type")==5: rune[e["abilityGameID"]]+=x.get("cost",0)
            if x.get("type")==6: rune["rp",e["abilityGameID"]]+=x.get("cost",0)/10
print("cost",rune)

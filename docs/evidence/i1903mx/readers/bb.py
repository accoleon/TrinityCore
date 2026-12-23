import sys,json,collections as C,statistics as st,bisect
R="/home/accoleon/wowmidnight/stacks/active/i1903lp/tree/docs/evidence/i1903mj/readers"; sys.path.insert(0,R); sys.dont_write_bytecode=True
import ref
m,r=ref.fight(); pl=r.players(); t=next(i for i,p in pl.items() if p["role"]=="tank"); A,ab=r.master(); f=lambda e:r.fs(e["timestamp"])
cs=[(f(e),e["abilityGameID"]) for e in r.events("Casts") if e["type"]=="cast" and e["sourceID"]==t]
bb=[x for x,s in cs if s==50842]; H=C.defaultdict(list)
for e in r.events("DamageDone"):
    if e["type"]=="damage" and e["sourceID"]==t and e["abilityGameID"]==50842: H[round(f(e),1)].append(e)
g=[];
for x in sorted(H):
    if g and x-g[-1][0]<=.25: g[-1][1]+=len(H[x])
    else: g.append([x,len(H[x])])
print("BB casts",len(bb),"hit groups",len(g),"mean targets",st.mean(x[1] for x in g))
a=[f(e) for e in r.events("Buffs") if e.get("targetID")==t and e["abilityGameID"]==1265982 and e["type"]=="applybuff"]
rm=[f(e) for e in r.events("Buffs") if e.get("targetID")==t and e["abilityGameID"]==1265982 and e["type"]=="removebuff"]
pa=[f(e) for e in r.events("Buffs") if e.get("targetID")==t and e["abilityGameID"]==1265968 and e["type"] in("applybuff","refreshbuff")]
pr=[f(e) for e in r.events("Buffs") if e.get("targetID")==t and e["abilityGameID"]==1265968 and e["type"]=="removebuff"]
near=lambda x,L:min((abs(x-y),y-x) for y in L)
print("echo applied near BB cast",sum(near(x,bb)[0]<.15 for x in a),"of",len(a)); far=[x for x in a if near(x,bb)[0]>=.15]
print("other echo applies: what cast is near",C.Counter(min(((abs(x-y),s) for y,s in cs))[1] for x in far),[round(min(abs(x-y) for y,s in cs),2) for x in far[:20]])
print("empowered removed near BB",sum(near(x,bb)[0]<.15 for x in pr),len(pr),"echo removed followed by hits",sum(near(x,[q[0] for q in g])[0]<.3 for x in rm),len(rm))
print("groups: near cast",sum(near(x[0],bb)[0]<.25 for x in g),"near echo end",sum(near(x[0],rm)[0]<.25 for x in g))
hs=[x for x,s in cs if s in(206930,433895)]; print("procs of 1265968",len(pa),"near HS/VS cast",sum(near(x,hs)[0]<.2 for x in pa))
hh=C.Counter(e["abilityGameID"] for e in r.events("DamageDone") if e["type"]=="damage" and (e["sourceID"]==t) and e["abilityGameID"] in (206930,433895,460501)); print("HS hits",hh)
# 5 examples
for x in far[:8]: print(round(x,2),[(round(y-x,2),s,ab.get(s)) for y,s in cs if -1<y-x<.3], [(round(y-x,2),n) for y,n in g if -.5<y-x<4])

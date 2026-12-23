"""coef.py: noncrit amount / (attack power x (1 + versatility)) per ability; log and ours: 20/50/80 percent quantile, and the mean."""
import sys,json,collections as C,statistics as st,bisect
R="/home/accoleon/wowmidnight/stacks/active/i1903lp/tree/docs/evidence/i1903mj/readers"; sys.path.insert(0,R); sys.dont_write_bytecode=True
import ref,mj
m,r=ref.fight(); pl=r.players(); t=next(i for i,p in pl.items() if p["role"]=="tank"); A,ab=r.master(); own=r.owner()
c=[(r.fs(e["timestamp"]),e["attackPower"],e["versatility"]/10100+(.05 if r.fs(e["timestamp"])<0 else 0)) for e in r.events("Casts") if e["type"]=="cast" and e["sourceID"]==t and e.get("attackPower")]
def near(c,ts,x):
    i=bisect.bisect_left(ts,x); j=min((k for k in (i-1,i) if 0<=k<len(c)),key=lambda k:abs(ts[k]-x)); return c[j] if abs(ts[j]-x)<1.2 else None
def coll(c,rows):
    ts=[x[0] for x in c]; o=C.defaultdict(list)
    for x,k,v in rows:
        n=near(c,ts,x)
        if n: o[k].append(v/n[1]/(1+n[2]))
    return o
src=lambda e:"own" if e["sourceID"]==t else {27893:"drw",217228:"beast",26125:"ghoul"}.get(A[e["sourceID"]].get("gameID"),"pet")
L=coll(c,[(r.fs(e["timestamp"]),(src(e),e["abilityGameID"]),e.get("amount",0)+e.get("absorbed",0)) for e in r.events("DamageDone") if e["type"]=="damage" and (e["sourceID"]==t or own.get(e["sourceID"])==t) and e.get("hitType")==1 and not e.get("overkill")])
O=C.defaultdict(list)
for P in mj.load("work/p"):
    g=next(k for k,v in P["mem"].items() if v=="Blood"); E=[e for e in P["ev"] if e[1]==g and e[2]=="damage"]
    w=[(e[0],e[4]["ap"],e[4]["vers_pct"]/100) for e in E if e[3]=="white"]
    for k,v in coll(w,[(e[0],({None:"own",27893:"drw",217228:"beast",26125:"ghoul"}.get(e[4].get("source_entry"),"pet"),e[4]["spell"] or 1),e[4]["amount"]) for e in E if e[3]=="done" and e[4].get("target_entry") and not e[4]["crit"] and not e[4]["killed"]]).items(): O[k]+=v
q=lambda v:[round(sorted(v)[int(len(v)*x)],3) for x in (.1,.3,.5,.7,.9)]
for k in sorted(L,key=lambda k:-sum(L[k])):
    if len(L[k])>=15 and len(O.get(k,[]))>=15: print(k,ab.get(k[1]),len(L[k]),len(O[k]),"log",q(L[k]),"ours",q(O[k]),"mean ratio %.2f"%(st.mean(O[k])/st.mean(L[k])),"median ratio %.2f"%(st.median(O[k])/st.median(L[k])))

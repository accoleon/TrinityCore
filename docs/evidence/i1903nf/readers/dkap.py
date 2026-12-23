"""dkap.py DB: the Blood Death Knight's attack power by the timed strength and mastery auras on it: log (casts) against ours (white hits)."""
import sys; sys.dont_write_bytecode=True
sys.path.insert(0,"/home/accoleon/wowmidnight-runtime/stacks/active/i1903nf/tree/docs/evidence/i1903mj/readers")
import ref,json,sqlite3,collections as C,statistics as st
m,r=ref.fight(); pl=r.players(); t=next(i for i,p in pl.items() if p["role"]=="tank"); _,ab=r.master()
ev=sorted([(e["timestamp"],1,e["attackPower"]) for e in r.events("Casts") if e["type"]=="cast" and e["sourceID"]==t and e.get("attackPower")]+
 [(e["timestamp"],0,e) for e in r.events("Buffs") if e.get("targetID")==t],key=lambda x:(x[0],x[1]))
on=C.Counter(); rows=[]
for ts,k,v in ev:
    if k: rows.append((v,dict(on))); continue
    s=v["abilityGameID"]; y=v["type"]
    if y=="applybuff": on[s]=1
    elif y in("applybuffstack","removebuffstack"): on[s]=v.get("stack",1)
    elif y=="removebuff": on.pop(s,None)
print("log n",len(rows),"mean",st.mean(a for a,_ in rows),"quantiles",[round(x) for x in st.quantiles([a for a,_ in rows],n=10)])
import numpy as np
ids=[s for s in {s for _,o in rows for s in o} if .02<sum(s in o for _,o in rows)/len(rows)<.98]
X=np.array([[1]+[o.get(s,0) for s in ids] for _,o in rows],float); Y=np.log([a for a,_ in rows])
c,*_=np.linalg.lstsq(X,Y,rcond=None); res=Y-X@c
print("log base %.0f resid %.4f"%(np.exp(c[0]),res.std()))
for s,x in sorted(zip(ids,c[1:]),key=lambda z:-abs(z[1])):
    if abs(x)>.004: print("  ",s,ab.get(s),"%+.2f%% per stack, mean stacks %.2f"%(100*(np.exp(x)-1),np.mean([o.get(s,0) for _,o in rows])))
db=sqlite3.connect(sys.argv[1]); A=[]; P=[]
for (p,) in db.execute("select payload from event join bot using(guid) where run_id=3 and feature='damage' and type='white' and name like 'Kedrel%'"):
    d=json.loads(p); A.append(d["ap"]); P.append(d["primary"])
print("ours n",len(A),"mean",st.mean(A),"quantiles",[round(x) for x in st.quantiles(A,n=10)]); q=[a/p for a,p in zip(A,P)]
print("ours primary quantiles",[round(x) for x in st.quantiles(P,n=10)],"ap/primary",[round(x,3) for x in st.quantiles(q,n=10)],"min ap",min(A),"min primary",min(P))
print(C.Counter(round(x,3) for x in q).most_common(12))

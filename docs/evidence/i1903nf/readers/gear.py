"""gear.py DB: gear effects per specialization: the hit before the target's mitigation (non-critical, over 1 + versatility) in the log
against ours. Item effects scale with the item, so attack power is not divided out."""
import sys; sys.dont_write_bytecode=True
sys.path.insert(0,"/home/accoleon/wowmidnight-runtime/stacks/active/i1903nf/tree/docs/evidence/i1903mj/readers")
import ref,json,sqlite3,bisect,collections as C,statistics as st
IDS=[int(x) for x in sys.argv[2].split(",")] if len(sys.argv)>2 else [1286970,1287663,1306635,1306639,1306604,1306624,1310209,1310088,1305374]
m,r=ref.fight(); pl=r.players(); sp={i:p["spec"].split("-")[1] for i,p in pl.items()}; A,ab=r.master()
V=C.defaultdict(list)
for e in r.events("Casts"):
    if e["type"]=="cast" and e.get("sourceID") in pl and "versatility" in e: V[e["sourceID"]].append((e["timestamp"],e["versatility"]/10000))
def near(v,x):
    i=bisect.bisect_left(v,(x,)); j=min((k for k in(i-1,i) if 0<=k<len(v)),key=lambda k:abs(v[k][0]-x)); return v[j][1] if abs(v[j][0]-x)<1500 else None
L=C.defaultdict(list); LM=C.defaultdict(list)
for e in r.events("DamageDone"):
    if e["type"]=="damage" and e.get("sourceID") in pl and e["abilityGameID"] in IDS and e.get("hitType")==1:
        v=near(V[e["sourceID"]],e["timestamp"])
        if v is not None:
            k=(e["abilityGameID"],sp[e["sourceID"]]); L[k].append(e["unmitigatedAmount"]/(1+v)); 
            if e.get("mitigated") is not None: LM[k].append(e.get("amount",0)+e.get("absorbed",0)+e.get("overkill",0) and (e.get("amount",0)+e.get("absorbed",0)+e.get("overkill",0))/e["unmitigatedAmount"])
db=sqlite3.connect(sys.argv[1]); names={"Kedrel":"Blood","Braev":"Holy","Gelvein":"Arms","Gouglor":"Elemental","Tethou":"Subtlety"}
W=C.defaultdict(list); O=C.defaultdict(list); ks=set()
for g,n,t,ty,p in db.execute("select e.guid,b.name,t,type,payload from event e join bot b using(guid) where run_id=3 and feature='damage' and type in('white','done') and (type='white' or "+" or ".join(f"payload like '%{i}%'" for i in IDS)+") order by t"):
    s=next((v for k,v in names.items() if n.startswith(k)),None)
    if not s: continue
    d=json.loads(p)
    if ty=="white": W[g].append((t,d["vers_pct"]/100))
    elif d.get("spell") in IDS and not d["crit"] and not d.get("source_entry"): O[(d["spell"],s)].append((g,t,d)); ks|=set(d)
print("fields",sorted(ks))
q=lambda v:[round(sorted(v)[int(len(v)*x)]) for x in(.1,.3,.5,.7,.9)] if v else []
for k in sorted(set(L)|set(O)):
    o=[]
    for g,t,d in O.get(k,[]):
        v=near(W[g],t) if W[g] else None
        if v is not None and not d.get("killed"): o.append(d["amount"]/(1+v))
    a=[d["amount"] for _,_,d in O.get(k,[]) if not d.get("killed")]
    print(k,ab.get(k[0]),"log n",len(L.get(k,[])),q(L.get(k,[])),"mitigation",round(st.median(LM[k]),2) if LM.get(k) else "-","| ours n",len(o),"over vers",q(o),"raw",q(a))

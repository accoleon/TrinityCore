"""dummy.py DB START_MS SECONDS: the staged Blood Death Knights at their dummies, per bot: strikes, targets and sources of the corrected effects."""
import sqlite3,json,sys,collections as C,statistics as st
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); a=int(sys.argv[2]); b=a+int(sys.argv[3])*1000
N={g:n for g,n in c.execute("select guid,name from bot") if n.startswith("Kedrel")}
for g,n in sorted(N.items(),key=lambda x:x[1]):
    E=[(t/1000,y,json.loads(p)) for t,y,p in c.execute("select t,feature||'.'||type,payload from event where guid=? and t between ? and ? and (feature in('damage','rotation')) order by t,id",(g,a,b))]
    D=[(t,p) for t,y,p in E if y=="damage.done"]
    if len(D)<2: print(n,"no damage"); continue
    s=D[-1][0]-D[0][0]; K=C.Counter(p["spell"] for t,y,p in E if y.startswith("rotation.cast_") and y!="rotation.cast_refused")
    src=lambda p:{None:"own",27893:"weapon",217228:"beast",26125:"ghoul"}.get(p.get("source_entry"),"other"); H=C.defaultdict(list)
    for t,p in D: H[src(p),p["spell"]].append((t,p["amount"],p["target_guid"],p["crit"]))
    print(f"== {n} {s:.0f} s, {sum(p['amount'] for _,p in D)/s/1e3:.0f}k/s; casts a minute",{k:round(v*60/s,1) for k,v in K.most_common(9)})
    for k,v in sorted(H.items(),key=lambda x:-sum(y[1] for y in x[1]))[:18]: print(f"   {k[0]:7}{k[1]:8} {sum(x[1] for x in v)/s/1e3:6.1f}k/s {len(v)*60/s:6.1f}/min mean {st.mean(x[1] for x in v)/1e3:6.1f}k crit {st.mean(x[3] for x in v):.2f}")
    G=[]
    for t,*_ in H["own",50842]:
        if not G or t-G[-1]>.25: G.append(t)
    near=lambda x:any(abs(x-y)<=.12 for y in G)
    per=lambda k:sorted(C.Counter(C.Counter(round(x[0],1) for x in H[k]).values()).items())
    ds=C.defaultdict(list)
    for t,v,tg,cr in H["own",49998]: ds[round(t,2)].append((v,cr))
    r=[sorted((x[0] for x in v),reverse=True) for v in ds.values() if len(v)==3 and not any(x[1] for x in v)]
    print("   Blood Boil strikes",len(G),"casts",K[50842],"with a strike 3 s before and after",sum(near(x-3) and near(x+3) for x in G))
    print("   Vampiric Strike hits at one time: own",per(("own",433895)),"weapons",per(("weapon",433895)))
    print("   Death Strike share of the 2nd and 3rd enemy",[round(st.median(x[i]/x[0] for x in r),2) for i in (1,2)] if r else None,"casts",len(r))
    print("   eruptions",len({round(x[0]) for x in H["own",434246]+H["beast",434246]}),"Dancing Rune Weapon casts",K[49028],"runes before Heart/Vampiric Strike",sorted(C.Counter(p.get("runes_before") for t,y,p in E if y.startswith("rotation.cast_") and p.get("spell") in (206930,433895)).items()))

"""hunger.py: Insatiable Hunger 1238801 in the seven logs: (stacks at its end, seconds, who removed it, bearer)."""
import pickle,glob,collections as C
disp=pickle.load(open("logdisp.pkl","rb")); T=C.Counter()
for p in sorted(glob.glob("/home/accoleon/wowmidnight-runtime/evidence/i1903la/work/[BG]*.pkl")):
    D=pickle.load(open(p,"rb")); st={}; end=[]; cls={i:D["actors"][i]["subType"] for i in D["players"]}
    for x in sorted(D["DebuffsF"],key=lambda x:x["timestamp"]):
        if x["abilityGameID"]!=1238801: continue
        k=x["targetID"]
        if x["type"]=="applydebuff": st[k]=[x["timestamp"],1]
        elif x["type"]=="applydebuffstack" and k in st: st[k][1]=x["stack"]
        elif x["type"]=="removedebuff" and k in st:
            q=[y for y in disp[D["name"]] if y.get("extraAbilityGameID")==1238801 and y["targetID"]==k and abs(y["timestamp"]-x["timestamp"])<200]
            t0,n=st.pop(k); by=cls[q[0]["sourceID"]] if q else "-"; end.append((n,round((x["timestamp"]-t0)/1e3,1),by,cls[k])); T[(f"{n} stack",by,"itself" if q and q[0]["sourceID"]==k else "another" if q else "-")]+=1
    print(D["name"],end)
print(dict(T))

import sys,collections as C
sys.dont_write_bytecode=True
import mj
n=C.Counter();k=C.Counter();sz=C.defaultdict(list)
for s in("no","nb","mj"):
    for P in mj.load("../pk/"+s if len(sys.argv)<2 else sys.argv[1]+"/"+s):
        for e in P["ev"]:
            if e[2]=="damage" and e[3]=="taken" and (e[4].get("source_entry") or 0)>200000:
                if any(a<=e[0]<=(b or 1e9)+3 for _,a,b,*_ in P["enc"]): continue
                r=mj.role(P["mem"].get(e[1],"x")); d=e[4]; m=d.get("max_hp") or 1
                key=(d["source"],d["spell"],"tank" if r=="tank" else "other",P["lv"]); n[key]+=1; sz[key].append((d["damage"]+d["absorbed"])/m)
                k[key]+=(d["damage"]+d["absorbed"])/m>.5
for key,v in sorted(k.items(),key=lambda x:-x[1]):
    if v: 
        q=sorted(sz[key]); print(key,"hits",n[key],"over50%",v,"median %.2f max %.2f"%(q[len(q)//2],q[-1]))

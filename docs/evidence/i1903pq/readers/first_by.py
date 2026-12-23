"""Per creature of the trash: the ability of the tank's first strike and how long after the party's first strike it lands; per member the ability that struck it before the tank."""
import sys, collections as C, statistics as st
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903pq')
import blood_open as B
AG=C.defaultdict(C.Counter); G=C.defaultdict(list); W=C.defaultdict(C.Counter); PR=C.defaultdict(C.Counter); SH=C.defaultdict(list)
for i in "26968381 22980036 27681167 27700909 26019547 26582959 26976463 aa ab ac ad ba bb bc bd".split():
    d=B.load(i); t=d["tank"]; k="log "+t if len(i)>2 else "ours"; real={u["key"]:u for u in d["units"] if u["real"] and not u["touch"]}
    f={};ft={}
    for x in d["done"]:
        u=real.get(x[4]); 
        if not u or x[0]<u["start"]-.05 or any(b[0]<=x[0]<=(b[1] or 0) for b in d["boss"].values()): continue
        f.setdefault(x[4],(x[0],x[1],x[2]))
        if x[1]==t: ft.setdefault(x[4],(x[0],x[2]))
    n=0
    for key,(a,who,s) in f.items():
        b=ft.get(key); AG[k][B.nm(b[1]) if b else 'never']+=1; g=(b[0]-a) if b else 99; G[k].append(g)
        if "Beasttamer" in real[key]["name"]: SH[k].append(round(g,1))
        if who!=t: W[k][who]+=1; PR[k][who+' '+B.nm(s)]+=1
for k in AG:
    g=sorted(G[k]); n=len(g); print("==",k,n,"tank first",f"{sum(x<=0 for x in g)/n:.0%}","gap q50/75/90/95",[round(g[int(n*q)],1) for q in(.5,.75,.9,.95)],"over 3 s",sum(x>3 for x in g)/n, "sum of gaps<=20 per creature",round(sum(min(x,20) for x in g)/n,2))
    print("  tank's first strike:",", ".join(f"{a} {c/n:.0%}" for a,c in AG[k].most_common(9))); print("  struck before by:",W[k].most_common(5)); print("   with",PR[k].most_common(12)); s=sorted(SH[k]); print("   Beasttamer gaps",s[len(s)//2:])

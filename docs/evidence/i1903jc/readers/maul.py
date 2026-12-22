"""maul.py DB RUN: per Echoing Maul landing, who was hit by how many areas, mark bearers (Nalorakk's hit) and Echo hits, position, unmitigated and landed, health; first pulls."""
import sys,collections as C
sys.path.insert(0,__import__("os").path.dirname(__import__("os").path.abspath(__file__)))
from ours import load,role
for p in load(sys.argv[1],int(sys.argv[2]),"Nalorakk"):
    if p["len"]<60: continue
    print("==",p["tag"],p["result"],round(p["len"]))
    T=C.defaultdict(list)
    for t,g,k,ty,x,y,d in p["ev"]:
        if k=="Combat.damage" and ty=="taken" and d.get("spell")==1242887: T[round(t-.05)].append((role(p,g)[:5],"N" if d["source"]=="Nalorakk" else "E",d["damage"],round(d["hp"]/d["max_hp"]*100),x,y))
    drops=[]
    for s in sorted(T):
        by=C.defaultdict(list)
        for r,src,dm,h,x,y in T[s]: by[r,round(x),round(y)].append((src,dm,h))
        print(f" {s:4}"," | ".join(f"{r}({x},{y}) "+"+".join(f"{a}{b/1000:.0f}k" for a,b,_ in v)+f" ->{v[-1][2]}%" for (r,x,y),v in by.items()))

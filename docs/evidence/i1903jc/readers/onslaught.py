"""onslaught.py DB RUN: per Overwhelming Onslaught hit, each member: unmitigated hit, health after it, position; a hit of 0.5M or more was taken outside the barrier."""
import sys,collections as C
sys.path.insert(0,__import__("os").path.dirname(__import__("os").path.abspath(__file__)))
from ours import load,role,ROLE
R={v:k for k,v in ROLE.items()}
for p in load(sys.argv[1],int(sys.argv[2]),"Nalorakk"):
    if p["len"]<60: continue
    print("==",p["tag"],p["result"],round(p["len"]),[(round(d[1]),role(p,d[0]),d[2]) for d in p["deaths"]])
    T=C.defaultdict(list)
    for t,g,k,ty,x,y,d in p["ev"]:
        if k=="Combat.damage" and ty=="taken" and d.get("spell")==1297793: T[round(t-.05)].append((role(p,g),d["original"],d["damage"],d["absorbed"],d["hp"],d["max_hp"],x,y,t))
    for s in sorted(T):
        print(f" {s:4}"," | ".join(f"{r[:5]} {o/1000:.0f}k hp {h/m*100:.0f}% ({x:.0f},{y:.0f})" for r,o,dm,a,h,m,x,y,t in sorted(T[s])))

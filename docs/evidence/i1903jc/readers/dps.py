"""dps.py DB RUN: per Nalorakk pull, damage done to him in 20 s bins by member (thousands per second)."""
import sys,collections as C
sys.path.insert(0,__import__("os").path.dirname(__import__("os").path.abspath(__file__)))
from ours import load,role
for p in load(sys.argv[1],int(sys.argv[2]),"Nalorakk"):
    if p["len"]<60: continue
    B=C.defaultdict(lambda:C.Counter())
    for t,g,k,ty,x,y,d in p["ev"]:
        if k=="Combat.damage" and ty in("done","white","pet_white") and d.get("target_entry")==246404: B[int(t//20)*20][role(p,g)[:5]]+=(d.get("amount") or d.get("damage") or d.get("original") or 0)
    print("==",p["tag"],p["result"],round(p["len"]))
    for b in sorted(B): print(f"  {b:4}"," ".join(f"{r} {v/20000:.0f}k" for r,v in sorted(B[b].items())),"| all",round(sum(B[b].values())/20000))

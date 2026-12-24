import sys
from lib import *
for r in ("26582959","26019547"):
    s=refside(r); p=s.hp["Brewmaster"]; print(s.tag,[(round(x[0]),round(x[4]),round(x[3])) if 0 else (round(x[0]),round(x[3]),round(x[4])) for x in p if 14<x[0]<56][::3])
    seen={}
    for t,w,ab,a,(n,u),_ in s.dmg:
        if n!="Starvation Effigy" and u not in seen: seen[u]=(round(t,1),w[:4],n[:14])
    print("  first hits",sorted(seen.values())[:18])
q=db(sys.argv[1])
for kid in map(int,sys.argv[2:]):
    s=ourside(kid,sys.argv[1]); o=[]
    for x in s.hp["Brewmaster"]:
        if 14<x[0]<64 and (not o or x[0]-o[-1][0]>1.4): o.append((round(x[0]),round(x[3]),round(x[4])))
    print(s.tag,o); seen={}
    for t,w,ab,a,(n,u),_ in sorted(s.dmg,key=lambda z:z[0]):
        if n!="Starvation Effigy" and u not in seen: seen[u]=(round(t,1),w[:4],n[:14])
    print("  first hits",sorted(seen.values())[:18])

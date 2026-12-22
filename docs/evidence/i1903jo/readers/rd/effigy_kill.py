import sys; sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903is/tree/docs/evidence/i1903is/readers")
import pickle, collections as C
from common import *
from names import N as DB2
R=pickle.load(open("ref.pkl","rb"));O=pickle.load(open("a2.pkl","rb")); AB=R["abil"]
for n,P in [("ref",R)]+list(O.items()):
    E={}
    for x in sorted(P["done"],key=lambda x:x[0]):
        if x[4]==EFFIGY: E.setdefault(x[5],[]).append(x)
    print(n)
    for k,v in E.items():
        if v[0][0]>65: continue
        ab=C.Counter()
        for x in v: ab[(x[1], AB.get(x[2]) or DB2(x[2]) if x[2]>1 else "melee")]+=x[3]
        print("  first %.1f last %.1f (%.1f s) %.2fM"%(v[0][0],v[-1][0],v[-1][0]-v[0][0],sum(x[3] for x in v)/1e6)," ".join(f"{a[0][:4]}:{a[1][:14]} {b/1e6:.2f}" for a,b in ab.most_common(7)))

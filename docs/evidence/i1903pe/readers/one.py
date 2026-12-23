"""one.py KEY MEMBER FROM TO [cut]: every row of one member and its place each second."""
import sys,pickle
K,M,A,Z=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); cut=int(sys.argv[5]) if len(sys.argv)>5 else 260
ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; lp=None
SKIP=("damage.taken","damage.white","heal.projection","metrics.aura","rotation.cast_verified","spacing.party_sight")
for t,m,f,x,y,p in ev:
    if A<=t<Z and m==M:
        if f in SKIP: continue
        q={k:(round(v,1) if isinstance(v,float) else v) for k,v in p.items() if k not in("group","instance_id","chain")}
        print(f"{t:.2f} ({x:.0f},{y:.0f}) {f} {q}"[:cut])

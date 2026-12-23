"""walks.py PICKLES LEVEL: each tank walk (class walk, not in a draw) in the stretch Sentinel's death to Nalorakk's pull: runs of walk seconds, joined over gaps of 3 s or less of wait."""
import sys, math, collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903qb/r')
import mj, keys
def setup(P):
    o=keys.build(P); m=keys.marks(o["kill"],o["end"]); tk=next(g for g in P["mem"] if mj.role(P["mem"][g])=="tank")
    beg={};D=[]
    for e in P["ev"]:
        if e[2]=="pull" and e[3]=="chain" and e[1]==tk:
            if e[4].get("result")=="begin": beg.setdefault(e[4]["chain"],e[0])
            if e[4].get("result")=="stand" and e[4]["chain"] in beg: D.append((beg.pop(e[4]["chain"]),e[0]))
    return o,m,tk,D
if __name__=="__main__":
  for P in mj.load(sys.argv[1]):
    if P["lv"]!=int(sys.argv[2]): continue
    o,m,tk,D=setup(P); a,b=m[4],m[5]
    if a is None: print(P["s"],"no sentinel kill");continue
    b=b if b is not None else len(o["cls"])
    dr=lambda s:any(x<=s<y for x,y in D)
    W=[s for s in range(int(a),int(b)) if o["cls"][s]=="walk" and not dr(s)]
    k=C.Counter(("draw" if dr(s) and o["cls"][s]!="recover" else o["cls"][s]) for s in range(int(a),int(b)))
    print(f"## {P['s']}+{P['lv']} route {P.get('route')} Sentinel dead {a:.0f} Nalorakk {m[5]} walk {len(W)} {dict(k)}")
    pos=[(e[0],e[5],e[6]) for e in P["ev"] if e[1]==tk and e[5] is not None]
    R=[]
    for s in W:
        if R and s-R[-1][1]<=4 : R[-1][1]=s;R[-1][2]+=1
        else: R.append([s,s,1])
    for x,y,n in R:
        q=[p for p in pos if x-0.5<=p[0]<=y+1.5]
        L=sum(math.dist(q[i][1:],q[i+1][1:]) for i in range(len(q)-1))
        print(f"  {x}-{y} {n}s ({q[0][1]:.0f},{q[0][2]:.0f})->({q[-1][1]:.0f},{q[-1][2]:.0f}) path {L:.0f} yd net {math.dist(q[0][1:],q[-1][1:]):.0f}")

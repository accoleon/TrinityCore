import sys, math, pickle
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/nav-links")
exec(open("flood.py").read().split("for name, pt in")[0])
isl=pickle.load(open("islands.pkl","rb"))
floor=isl["floor"]; island=isl["island"]
pA=flood((344.7,30.0,503.3)); pB=flood((370,30,501.8))
def verts(s):
    return [recast_to_world(m.tile(tx,ty).verts[i]) for tx,ty,p in s for i in m.tile(tx,ty).polys[p][0]]
fv=[v for v in verts(floor) if 300<v[0]<420 and -20<v[1]<100]
for name,s in [("island",island),("pocketA",pA),("pocketB",pB)]:
    bv=[a for a,b in edges(s)]
    cands=[]
    for b in bv:
        for f in fv:
            d=math.hypot(b[0]-f[0],b[1]-f[1]); dz=f[2]-b[2]
            cands.append((d,dz,b,f))
    print(name, "pockets A/B same:", bool(pA & pB))
    # best by 2D distance for downward (dz<0) and upward (dz>0)
    for label,flt in [("down",lambda c:c[1]<-1),("up<=3",lambda c:0<=c[1]<=3),("up any",lambda c:c[1]>0)]:
        cs=sorted([c for c in cands if flt(c)])[:4]
        for d,dz,b,f in cs: print("  %s d2=%.1f dz=%.1f from (%.1f,%.1f,%.1f) to (%.1f,%.1f,%.1f)"%(label,d,dz,*b,*f))

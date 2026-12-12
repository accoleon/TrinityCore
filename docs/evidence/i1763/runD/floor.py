import sys, math
sys.argv=[sys.argv[0]]
exec(open("/tmp/i1763rd/radial.py").read().split("for x, y in")[0])
res=[]
for deg in range(0,360,5):
    a=math.radians(deg); r=10.0; last=None; z0=None
    while r<70:
        L=[z for z in layers(WELL[0]+r*math.cos(a),WELL[1]+r*math.sin(a)) if z<526]
        if not L: break
        if z0 is None: z0=L[0]
        if L[0]-z0>0.5: break
        last=r; r+=0.25
    res.append((deg,last))
print(' '.join(f"{d}:{r}" for d,r in res))
v=sorted(r for d,r in res if not (160<=d<=200))
print("min",v[0],"p10",v[len(v)//10],"median",v[len(v)//2],"max",v[-1])

# Item 1160 part 5: cross-sections (x = const) of the keep WMO's collision faces on the loft ramp.
# cross.py <dump_FILE0001AD93.xxx.txt> x0 x1 step zmin zmax: per slice, walkable (up, slope < 55) collision segments
# (y range, z) and the wall/other collision segments that cut the same z band.
import math, sys
mid=0.5*64*533.33333333
pos=(17300.80859375, 14972.1865234375, 77.33799743652344); rot=(0.0,68.5,0.0)
def rotZYX(z,y,x):
    cz,sz,cy,sy,cx,sx=math.cos(z),math.sin(z),math.cos(y),math.sin(y),math.cos(x),math.sin(x)
    return [[cz*cy, cz*sy*sx-sz*cx, cz*sy*cx+sz*sx],[sz*cy, sz*sy*sx+cz*cx, sz*sy*cx-cz*sx],[-sy, cy*sx, cy*cx]]
R=rotZYX(math.radians(rot[1]),math.radians(rot[0]),math.radians(rot[2]))
def W(v):
    p=[sum(R[i][k]*v[k] for k in range(3))+pos[i] for i in range(3)]
    return (mid-p[0], mid-p[1], p[2])
x0,x1,st,zmin,zmax=map(float,sys.argv[2:7])
# AXIS=y: slices at y = const (x0 x1 are then y values) and segments are x ranges
import os
AX=1 if os.environ.get('AXIS')=='y' else 0; OT=1-AX
tris=[]
def faces():
    # a generator --debugOutput map<map>_<x>_<y>.obj (its input: WMO + M2 + terrain, as recast sees it), or the WMO dump
    if sys.argv[1].endswith('.obj'):
        V=[]
        for line in open(sys.argv[1]):
            if line.startswith('v '):
                a=line.split(); V.append((float(a[3]),float(a[1]),float(a[2])))
            elif line.startswith('f '):
                yield 0x08, [V[int(x.split('/')[0])-1] for x in line.split()[1:4]]
        return
    for line in open(sys.argv[1]):
        if not line.startswith('T '): continue
        a=line.split(); yield int(a[3],16), [W(tuple(map(float,a[5+3*k:8+3*k]))) for k in range(3)]
for f1,w in faces():
    render=(f1&0x20) and not (f1&0x04); coll=bool(f1&0x08) or bool(render)
    if not coll: continue
    if max(q[AX] for q in w)<x0 or min(q[AX] for q in w)>x1 or max(q[2] for q in w)<zmin or min(q[2] for q in w)>zmax: continue
    u=[w[1][k]-w[0][k] for k in range(3)]; t=[w[2][k]-w[0][k] for k in range(3)]
    n=(u[1]*t[2]-u[2]*t[1], u[2]*t[0]-u[0]*t[2], u[0]*t[1]-u[1]*t[0]); L=math.sqrt(sum(x*x for x in n)) or 1
    ang=math.degrees(math.acos(min(1,abs(n[2])/L))); up=n[2]>0
    tris.append((w, 'floor' if up and ang<55 else 'other', round(ang)))
x=x0
while x<=x1+1e-6:
    segs=[]
    for w,k,ang in tris:
        pts=[]
        for i in range(3):
            p,q=w[i],w[(i+1)%3]
            if (p[AX]-x)*(q[AX]-x)<0:
                s=(x-p[AX])/(q[AX]-p[AX]); pts.append((p[OT]+s*(q[OT]-p[OT]), p[2]+s*(q[2]-p[2])))
        if len(pts)==2:
            (ya,za),(yb,zb)=sorted(pts)
            if zmin<=max(za,zb) and min(za,zb)<=zmax: segs.append((k,round(ya,2),round(yb,2),round(za,2),round(zb,2),ang))
    print(f"{'xy'[AX]}={x:.2f}")
    for s in sorted(segs,key=lambda s:(s[0],s[3])): print("  ",s)
    x+=st

"""Nalorakk's floor from the navmesh tiles (map 2825), rasterized at 1 yd: cells reachable from the middle."""
import struct, glob, math, os, json
M='/home/accoleon/wowmidnight-runtime/data/mmaps/'
def polys(f):
    b=open(f,'rb').read(); h=struct.unpack_from('<4sIIIIIiiiiiii',b,20-0) if 0 else None
    o=20; magic,ver,x,y,layer,user,pc,vc,ml,dm,dv,dt,bv,om,ob=struct.unpack_from('<15i',b,o)
    v=o+100; p=v+12*vc
    V=[struct.unpack_from('<3f',b,v+12*i) for i in range(vc)]   # (y, z, x) of the world
    for i in range(pc):
        q=p+32*i; idx=struct.unpack_from('<6H',b,q+4); fl,n,at=struct.unpack_from('<HBB',b,q+28)
        if at>>6==1: continue
        yield [(V[k][2],V[k][0],V[k][1]) for k in idx[:n]]
def raster(cx=4998,cy=-4846,cz=-23.4,r=60):
    S=set()
    for f in glob.glob(M+'2825_*.mmtile'):
        for P in polys(f):
            if min(p[0] for p in P)>cx+r or max(p[0] for p in P)<cx-r or min(p[1] for p in P)>cy+r or max(p[1] for p in P)<cy-r: continue
            z=sum(p[2] for p in P)/len(P)
            if abs(z-cz)>5: continue
            for i in range(math.floor(min(p[0] for p in P)),math.ceil(max(p[0] for p in P))+1):
                for j in range(math.floor(min(p[1] for p in P)),math.ceil(max(p[1] for p in P))+1):
                    s=[(P[(k+1)%len(P)][0]-P[k][0])*(j-P[k][1])-(P[(k+1)%len(P)][1]-P[k][1])*(i-P[k][0]) for k in range(len(P))]
                    if all(a>=-1e-3 for a in s) or all(a<=1e-3 for a in s): S.add((i,j))
    st=[min(S,key=lambda c:(c[0]-cx)**2+(c[1]-cy)**2)]; R=set(st)
    while st:
        i,j=st.pop()
        for c in ((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
            if c in S and c not in R and math.hypot(c[0]-cx,c[1]-cy)<r: R.add(c); st.append(c)
    return R
if __name__=='__main__':
    R=raster(); print(len(R),'yd2'); json.dump(sorted(R),open('/home/accoleon/wowmidnight-runtime/scratch/i1903pk-floor.json','w'))
    e=json.load(open('/home/accoleon/wowmidnight-runtime/scratch/i1903pk-echoes.json')); D={(round(d[2]),round(d[3])) for p in e.values() for d in p['drops']}
    for x in range(5058,4938,-3): print(x,''.join('E' if any((x+a,y+b) in D for a in(0,1,2) for b in (0,1)) else '#' if (x,y) in R else '.' for y in range(-4906,-4786,2)))

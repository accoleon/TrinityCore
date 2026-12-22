"""Islands of a map's navmesh for a player's filter (ground and water, no steep ground)."""
import sys,pickle,os,math
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/nav-links')
from navlinks import mesh as M
from collections import Counter
def build(mapid=2825,steep=False):
    f='/home/accoleon/wowmidnight-runtime/evidence/i1903hd/isl-%d-%d.pkl'%(mapid,steep)
    if os.path.exists(f): return pickle.load(open(f,'rb'))
    m=M.MapMesh('/home/accoleon/wowmidnight/data/mmaps',mapid)
    ok=lambda a: a!=10 or steep
    lab={};n=0;polys={}
    for (x,y) in list(m.index):
        t=m.tile(x,y)
        for i,(v,ne,a,pt) in enumerate(t.polys):
            if pt==0 and len(v)>=3: polys[(x,y,i)]=([M.recast_to_world(t.verts[k]) for k in v],a)
    adj={k:[c for c in m._neighbours(m.tile(k[0],k[1]),k[2]) if c in polys] for k in polys}
    rev={}
    for k,cs in adj.items():
        for c in cs: rev.setdefault(c,set()).add(k)
    for s in polys:
        if s in lab or not ok(polys[s][1]): continue
        n+=1;lab[s]=n;st=[s]
        while st:
            c=st.pop()
            for d in list(adj[c])+list(rev.get(c,())):
                if d not in lab and ok(polys[d][1]): lab[d]=n;st.append(d)
    size=Counter(lab.values())
    grid={}
    for k,(vs,a) in polys.items():
        xs=[v[0] for v in vs];ys=[v[1] for v in vs]
        for gx in range(int(min(xs)//4),int(max(xs)//4)+1):
            for gy in range(int(min(ys)//4),int(max(ys)//4)+1): grid.setdefault((gx,gy),[]).append(k)
    r=dict(polys=polys,lab=lab,size=size,grid=grid)
    pickle.dump(r,open(f,'wb'));return r
def closest(p,vs):
    x,y,z=p
    n=len(vs);inside=False
    for i in range(n):
        a=vs[i];b=vs[i-1]
        if (a[1]>y)!=(b[1]>y) and x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]: inside=not inside
    if inside:
        for i in range(1,n-1):
            a,b,c=vs[0],vs[i],vs[i+1]
            d=(b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1])
            if abs(d)<1e-6: continue
            u=((x-a[0])*(c[1]-a[1])-(c[0]-a[0])*(y-a[1]))/d; w=((b[0]-a[0])*(y-a[1])-(x-a[0])*(b[1]-a[1]))/d
            if u>=-.01 and w>=-.01 and u+w<=1.02: return 0.0,a[2]+u*(b[2]-a[2])+w*(c[2]-a[2])
        return 0.0,vs[0][2]
    best=(9e9,0)
    for i in range(n):
        a=vs[i];b=vs[i-1];dx,dy=b[0]-a[0],b[1]-a[1];l=dx*dx+dy*dy
        f=0 if l==0 else max(0,min(1,((x-a[0])*dx+(y-a[1])*dy)/l))
        d=math.hypot(a[0]+dx*f-x,a[1]+dy*f-y)
        if d<best[0]: best=(d,a[2]+f*(b[2]-a[2]))
    return best
def near(r,p,box=3.0,vert=5.0,any=False):
    c=[]
    g=r['grid'];seen=set()
    for gx in range(int((p[0]-box)//4),int((p[0]+box)//4)+1):
        for gy in range(int((p[1]-box)//4),int((p[1]+box)//4)+1):
            for k in g.get((gx,gy),()):
                if k in seen: continue
                seen.add(k)
                vs,a=r['polys'][k]
                d,z=closest(p,vs)
                if d<=box and abs(z-p[2])<=vert: c.append((math.hypot(d,z-p[2]),d,z,a,r['lab'].get(k,0),k))
    c.sort();return c
if __name__=='__main__':
    r=build()
    print(len(r['polys']),Counter(a for _,a in r['polys'].values()));print(r['size'].most_common(25),len(r['size']))
    P=[(4161.1,-5156.6,99.1),(4159.1,-5161.2,99.5),(4157,-5166.4,98.5),(4155.8,-5167,99.1),(4155.6,-5164.2,100.5),(4153.5,-5166.1,98.9),(4152.2,-5167.4,99.9),(4151,-5168.7,101.6),(4152.2,-5170,103.5),(4152.9,-5170.3,104.1),(4154.2,-5171.6,104.1),(4154.5,-5171.8,104.5),(4154.9,-5172.7,107.8),(4155,-5174.7,110.7),(4155.5,-5177.7,114.5),(4158.8,-5177,114.4),(4160,-5176,113)]
    for p in P:
        print(p,[(round(d,1),round(e,1),round(z,1),a,l,r['size'].get(l)) for d,e,z,a,l,k in near(r,p,4,8)[:6]])

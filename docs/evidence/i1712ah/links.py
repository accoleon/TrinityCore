import sys,math,json
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/nav-links')
from navlinks.mesh import MapMesh, world_to_recast, _point_in_poly, _surface_height
m=MapMesh('/home/accoleon/wowmidnight/data/mmaps',3004)
cache={}
def zs(x,y):
    k=(round(x,1),round(y,1))
    if k in cache: return cache[k]
    rc=world_to_recast((x,y,450)); out=[]
    for ref in m.tiles_for_point(rc):
        t=m.tile(ref.x,ref.y)
        for pv,_n,area,pt in t.polys:
            if pt!=0 or len(pv)<3: continue
            pts=[t.verts[i] for i in pv]
            if _point_in_poly(rc[0],rc[2],pts):
                hh=_surface_height(rc[0],rc[2],pts)
                if hh is None: hh=sum(p[1] for p in pts)/len(pts)
                out.append((hh,area))
    cache[k]=out; return out
def plat(x,y): return any(467.6<=z<=469.5 and a==11 for z,a in zs(x,y))
def venom(x,y):  # liquid surface over bed, no platform
    l=zs(x,y); return any(a==8 for z,a in l) and any(444<=z<446 for z,a in l) and not plat(x,y)
S=3
cells={}
for xi in range(530,772,S):
    for yi in range(-120,121,S):
        if math.hypot(xi-630,yi)>110: continue
        cells[(xi,yi)]=('P' if plat(xi,yi) else ('V' if venom(xi,yi) else '.'))
edge=[]
for (x,y),c in cells.items():
    if c!='P': continue
    vn=[(dx,dy) for dx in (-S,0,S) for dy in (-S,0,S) if cells.get((x+dx,y+dy))=='V']
    if not vn: continue
    pn=[(dx,dy) for dx in (-2*S,-S,0,S,2*S) for dy in (-2*S,-S,0,S,2*S) if cells.get((x+dx,y+dy))=='P']
    nx=sum(d[0] for d in vn)/len(vn)-sum(d[0] for d in pn)/len(pn); ny=sum(d[1] for d in vn)/len(vn)-sum(d[1] for d in pn)/len(pn)
    L=math.hypot(nx,ny)
    if L<1e-6: continue
    edge.append((x,y,nx/L,ny/L))
# greedy spacing
picked=[]
for e in sorted(edge,key=lambda e:(math.atan2(e[1],e[0]-630))):
    if all(math.hypot(e[0]-p[0],e[1]-p[1])>=9 for p in picked): picked.append(e)
links=[]
for (x,y,nx,ny) in picked:
    # A: first venom point outward with bed below; B: platform point inward with platform all round
    A=None
    for d in [2,3,4,5,6]:
        ax,ay=x+nx*d,y+ny*d
        if venom(ax,ay): A=(ax,ay); break
    B=None
    for d in [3,4,5,6,2]:
        bx,by=x-nx*d,y-ny*d
        if plat(bx,by) and all(plat(bx+ox,by+oy) for ox,oy in ((1.5,0),(-1.5,0),(0,1.5),(0,-1.5))): B=(bx,by); break
    if not A or not B: continue
    bz=max(z for z,a in zs(*B) if 467.6<=z<=469.5)
    links.append(dict(map_id=3004,from_x=round(A[0],1),from_y=round(A[1],1),from_z=444.8,to_x=round(B[0],1),to_y=round(B[1],1),to_z=round(bz,1),
        radius=30,bidirectional=0,kind='swim',comment='',verified=1,created_by='i1712ah'))
for l in links:
    ang=round(math.degrees(math.atan2(l['from_y'],l['from_x']-640))%360)
    l['comment']=f"The Twin Fangs venom pool (Pit of Fangs): the bed at {ang} deg round the arena to the platform edge; a fallen player swims up and climbs out"
print(len(edge),'edge cells',len(picked),'picked',len(links),'links')
json.dump(links,open('swim-links.json','w'),indent=1)
for l in links: print(l['from_x'],l['from_y'],'->',l['to_x'],l['to_y'],l['to_z'])

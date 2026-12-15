import sys,math
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/nav-links')
from navlinks.mesh import MapMesh, world_to_recast, _point_in_poly, _surface_height
m=MapMesh('/home/accoleon/wowmidnight/data/mmaps',3004)
def heights(x,y):
    rc=world_to_recast((x,y,450)); out=[]
    for ref in m.tiles_for_point(rc):
        t=m.tile(ref.x,ref.y)
        for pv,_n,area,pt in t.polys:
            if pt!=0 or len(pv)<3: continue
            pts=[t.verts[i] for i in pv]
            if _point_in_poly(rc[0],rc[2],pts):
                hh=_surface_height(rc[0],rc[2],pts)
                if hh is None: hh=sum(p[1] for p in pts)/len(pts)
                out.append((round(hh,1),area))
    return out
S=int(sys.argv[1]) if len(sys.argv)>1 else 4
for y in range(112,-113,-S):
    row=''
    for x in range(536,764,S):
        hs=heights(x,y)
        c='.'
        zs=[z for z,_ in hs]
        if any(467.5<=z<=470 for z in zs): c='P'
        elif any(466.0<=z<467.5 for z in zs): c='~'
        elif any(462<=z<466 for z in zs): c='s'
        elif any(z>470 for z in zs): c='^'
        elif any(444<=z<446 for z in zs): c='B'
        row+=c
    print(f'{y:5d} '+row)
print('areas sample', heights(687,-18), heights(700,0), heights(690,-15), heights(678,0))

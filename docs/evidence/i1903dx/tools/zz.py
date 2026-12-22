"""Every navmesh surface height of map 2825 at each x,y (all layers), and helpers. Usage: zz.py x,y [x,y...]"""
import sys
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/nav-links')
from navlinks import mesh as m
M=m.MapMesh('/home/accoleon/wowmidnight/data/mmaps',2825)
def layers(x,y):
    r=m.world_to_recast((x,y,0)); o=set()
    for ref in M.tiles_for_point(r):
        t=M.tile(ref.x,ref.y)
        for pv,_,_,pt in t.polys:
            if pt or len(pv)<3: continue
            pts=[t.verts[i] for i in pv]
            if m._point_in_poly(r[0],r[2],pts):
                h=m._surface_height(r[0],r[2],pts)
                o.add(round(h if h is not None else sum(p[1] for p in pts)/len(pts),2))
    return sorted(o)
def path(a,b):
    v=m.validate_pair('',2825,a,b,mesh=M); return v.verdict,v.reason
if __name__=='__main__':
    for a in sys.argv[1:]:
        x,y=map(float,a.split(',')); print(a,layers(x,y))

import sys, math, pickle
exec(open("flood.py").read().split("for name, pt in")[0])
from navlinks.mesh import world_to_recast, _point_in_poly, _surface_height
isl=pickle.load(open("islands.pkl","rb")); island=isl["island"]; floor=isl["floor"]
def h_in(s,x,y):
    r=world_to_recast((x,y,0)); out=[]
    for tx,ty,p in s:
        t=m.tile(tx,ty); pv=t.polys[p][0]; pts=[t.verts[j] for j in pv]
        if _point_in_poly(r[0],r[2],pts):
            h=_surface_height(r[0],r[2],pts); out.append(h)
    return out
iv=[recast_to_world(m.tile(tx,ty).verts[i]) for tx,ty,p in island for i in m.tile(tx,ty).polys[p][0]]
cx=sum(v[0] for v in iv)/len(iv); cy=sum(v[1] for v in iv)/len(iv); print("island centre %.1f %.1f"%(cx,cy))
fl=[s for s in floor if True]
# sample island edges outward directions
for a,b in edges(island):
    mx,my=(a[0]+b[0])/2,(a[1]+b[1])/2
    ex,ey=b[0]-a[0],b[1]-a[1]; L=math.hypot(ex,ey)
    if L<1.5: continue
    nx,ny=ey/L,-ex/L
    if (mx-cx)*nx+(my-cy)*ny<0: nx,ny=-nx,-ny
    near=(mx-nx*1.2,my-ny*1.2); far=(mx+nx*2.0,my+ny*2.0)
    hn=h_in(island,*near); hf=h_in(floor,*far)
    if hn and hf:
        print("edge mid (%.1f,%.1f) len %.1f  near (%.2f,%.2f,%.2f) far (%.2f,%.2f,%.2f) drop %.1f"%(mx,my,L,near[0],near[1],max(hn),far[0],far[1],max(hf),max(hn)-max(hf)))

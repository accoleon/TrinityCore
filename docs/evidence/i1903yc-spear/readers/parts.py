import sys,math,collections
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/nav-links')
from navlinks.mesh import *
from navlinks.mesh import _surface_height,_point_in_poly
m=MapMesh('/home/accoleon/wowmidnight/data/mmaps',2825)
comp={};size=[]
def flood(k):
    if k in comp:return comp[k]
    c=len(size);comp[k]=c;st=[k];n=0
    while st:
        q=st.pop();n+=1
        for r in m._neighbours(m.tile(q[0],q[1]),q[2]):
            if r not in comp: comp[r]=c;st.append(r)
    size.append(n);return c
def surf(x,y):
    r=world_to_recast((x,y,0));out=[]
    for ref in m.tiles_for_point(r):
        t=m.tile(ref.x,ref.y)
        for i,(pv,_,_,pt) in enumerate(t.polys):
            if pt: continue
            pts=[t.verts[v] for v in pv]
            if len(pts)<3 or not _point_in_poly(r[0],r[2],pts):continue
            h=_surface_height(r[0],r[2],pts)
            if h is None:h=sum(p[1] for p in pts)/len(pts)
            out.append((h,flood((ref.x,ref.y,i)),(ref.x,ref.y,i)))
    return sorted(out,key=lambda o:-o[0])
for name,bx,by,bz,R in [('xo',4881.71,-4851.62,-54.96,14),('xf',4867.33,-4852.82,-53.93,14)]:
    print(name,'at bot',[(round(h,2),c,size[c],k) for h,c,k in surf(bx,by)])
    print('rows y from +%d to -%d step 2, cols x step 2; h:component'%(R,R))
    for dy in range(R,-R-1,-2):
        row=[]
        for dx in range(-R,R+1,2):
            s=[o for o in surf(bx+dx,by+dy) if abs(o[0]-bz)<9]
            row.append('/'.join('%.1f:%d'%(o[0]-bz,o[1]) for o in s) or '.')
        print('%4d '%dy+' '.join('%-9s'%c for c in row))
print({i:s for i,s in enumerate(size)}, 'unres',m.portals_unresolved,m.portals_mismatched)
def near(name,bx,by,bz,R=8,S=2):
    print('\n',name,'at bot',[(round(h,2),c,size[c]) for h,c,k in surf(bx,by) if abs(h-bz)<9])
    for dy in range(R,-R-1,-S):
        print('%4d '%dy+' '.join('%-11s'%('/'.join('%.1f:%d'%(o[0]-bz,o[1]) for o in surf(bx+dx,by+dy) if abs(o[0]-bz)<9) or '.') for dx in range(-R,R+1,S)))
for a in [('Torvekeld',4115.87,-5110.84,104.12),('Sindanuri',4232.74,-5197.98,103.83),('Garnokelm',4225.99,-5206.68,106.95)]: near(*a)
print({i:s for i,s in enumerate(size)})
near('paladin',4868.43,-4849.22,-54.14)

import sys,math
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/nav-links')
from navlinks.mesh import MapMesh
m=MapMesh('/home/accoleon/wowmidnight/data/mmaps',3004)
def h(x,y,z,tol=1.5):
    a=m.anchor((x,y,z),tolerance=tol)
    return a
for ang in range(0,360,20):
    t=math.radians(ang)
    plat=None; bed=None; surf=None
    for r10 in range(0,900):
        r=r10/10; x=640+r*math.cos(t); y=r*math.sin(t)
        if m.anchor((x,y,468.4),tolerance=0.6): plat=r
        if bed is None and m.anchor((x,y,444.8),tolerance=0.6): bed=r
    print(ang,'platform edge r',plat,'bed starts r',bed)

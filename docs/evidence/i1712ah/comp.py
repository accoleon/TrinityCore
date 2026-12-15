import sys,math
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/nav-links')
from navlinks.mesh import MapMesh, recast_to_world
m=MapMesh('/home/accoleon/wowmidnight/data/mmaps',3004)
def comp(pt):
    a=m.anchor(pt)
    start=(a.tile.x,a.tile.y,a.poly_index); seen={start}; fr=[start]
    while fr:
        c=fr.pop(); t=m.tile(c[0],c[1])
        for n in m._neighbours(t,c[2]):
            if n not in seen: seen.add(n); fr.append(n)
    cs=[recast_to_world(m.poly_centre((m.tile(k[0],k[1]),k[2]))) for k in seen]
    return cs
for name,pt in [('bed',(690,-15,444.8)),('hole',(605,2,444.8))]:
    cs=comp(pt)
    xs=[c[0] for c in cs];ys=[c[1] for c in cs];zs=[c[2] for c in cs]
    print(name,len(cs),'x',round(min(xs)),round(max(xs)),'y',round(min(ys)),round(max(ys)),'z',round(min(zs),1),round(max(zs),1))
    # angular/radial coverage round (640,0)
    import collections
    buck=collections.defaultdict(list)
    for c in cs:
        ang=int(math.degrees(math.atan2(c[1],c[0]-640))%360//30)*30; r=math.hypot(c[0]-640,c[1])
        buck[ang].append((round(r),round(c[2],1)))
    for k in sorted(buck): print('  ang',k,'n',len(buck[k]),'r',min(r for r,_ in buck[k]),max(r for r,_ in buck[k]),'z',min(z for _,z in buck[k]),max(z for _,z in buck[k]))
cs=comp((678,0,468.4))
import collections
sel=[c for c in cs if math.hypot(c[0]-640,c[1])<95 and 455<c[2]<472]
print('platform comp polys near pool',len(sel))
buck=collections.defaultdict(list)
for c in sel:
    ang=int(math.degrees(math.atan2(c[1],c[0]-640))%360//15)*15; r=math.hypot(c[0]-640,c[1])
    buck[ang].append((round(r),round(c[2],1),round(c[0]),round(c[1])))
for k in sorted(buck):
    b=sorted(buck[k]); print('  ang',k,'n',len(b),'rmax',b[-1],'low z',min(b,key=lambda t:t[1]))

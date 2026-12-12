import json, math, sys
OFF=float(sys.argv[1]); Z=float(sys.argv[2])  # OFF: yd outward of the 526 contour line; Z: height
S=json.load(open('work/coffins3.json')); out={}
for k,v in S.items():
    o=v[0][3]; well=(o)  # facing the well; outward = o+pi
    dx,dy=math.cos(o+math.pi),math.sin(o+math.pi)
    out[k]=[(round(x+(OFF-1.4)*dx,2),round(y+(OFF-1.4)*dy,2),Z,o) for x,y,z,o in v]
f='tree/sql/updates/world/master/2026_12_12_02_world_nekzali_sarcophagi_on_ledge.sql'
s=open(f).read().split('\n')
keep=[l for l in s if not l.startswith('(')]
while keep and keep[-1]=='': keep.pop()
rows=[];i=0
for k in ('south-east','north-east','south-west','north-west'):
    for x,y,z,o in out[k]:
        rows.append(f"(99830001+{i},261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,{x:.2f},{y:.2f},{z:.2f},{o:.4f},604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- {k}");i+=1
rows[-1]=rows[-1].replace('), --','); --')
open(f,'w').write('\n'.join(keep)+'\n'+'\n'.join(rows)+'\n')
json.dump(out,open('work/coffins-now.json','w'))
print(out['south-east'])

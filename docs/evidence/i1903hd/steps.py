"""The recorded walk of party tc's tank onto the ledge, judged step by step with the rule of BotFloorRules::JudgeStep on the navmesh."""
import isl
r=isl.build()
P=[(4161.1,-5156.6,99.1),(4159.1,-5161.2,99.5),(4157,-5166.4,98.5),(4155.8,-5167,99.1),(4155.6,-5164.2,100.5),(4153.5,-5166.1,98.9),(4152.2,-5167.4,99.9),(4151,-5168.7,101.6),(4152.2,-5170,103.5),(4152.9,-5170.3,104.1),(4154.2,-5171.6,104.1),(4154.5,-5171.8,104.5),(4154.9,-5172.7,107.8),(4155,-5174.7,110.7),(4155.5,-5177.7,114.5),(4158.8,-5177,114.4),(4160,-5176,113)]
def at(p):
    c=[q for q in isl.near(r,p,2,3)]
    return (c[0][4],r['size'][c[0][4]]) if c else (0,0)
import math
for a,b in zip(P,P[1:]):
    pa,pb=at(a),at(b);run=math.hypot(a[0]-b[0],a[1]-b[1]);rise=b[2]-a[2];lim=1.5+1.2*run
    if pa[0] and pa[0]==pb[0]: v='allowed' if abs(rise)<=lim else 'climb'
    elif not pb[0]: v='off_mesh' if pa[0] else 'allowed (starts off the mesh)'
    elif pb[1]<256: v='other_part'
    else: v='allowed'
    print(a,'->',b,'part %s(%s) -> %s(%s) run %.1f rise %.1f: %s'%(pa[0],pa[1],pb[0],pb[1],run,rise,v))

# per party around route pull 21: approach rows, engagements (name/route pull, s), kills; and what fills the time between the last engage of pull 20 and the first of 21
import sys,collections
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903ho/work/readers')
from common import *
for P in parties():
    if P.o is None: continue
    s=lambda t: round((t-P.o)/1000)
    E=[(e[0],e[5]['name'],route.get(e[5]['spawn_id'],0),e[5]['spawn_id']) for e in P.ev("feature='pull' and type='engaged'")]
    K=[(k[0],k[5]) for k in P.ev("feature='pull' and type='kill'")]
    e21=[e for e in E if e[2]==21]; e20=[e for e in E if e[2]==20]
    if not e21 or not e20: continue
    f=e21[0][0]
    print('==',P.suf,'pull 20 engaged',s(e20[0][0]),'-',s([e for e in e20 if e[0]<f][-1][0]),'| 21:',' '.join(f"{n.split()[-1][:7]}@{s(t)}" for t,n,r,i in e21[:12]))
    print('   kills',' '.join(str(s(t)) for t,_ in K if e20[0][0]<=t<=f+60000))
    for t,g,x,y,ty,p in P.ev("feature='pull' and type='approach'"):
        if g==P.tank and e20[0][0]<=t<=f+40000 and p['result']!='detour': print('   ',s(t),p['result'],p.get('when'),'leg',p.get('leg'),'/',p.get('legs'),p.get('head'),'on',p.get('on_way'),p.get('on_way_spawn'),(round(p['from_x']),round(p['from_y'])))

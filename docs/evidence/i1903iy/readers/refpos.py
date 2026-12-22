import sys
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903iy/tree/docs/evidence/i1903dv')
from ref_geometry import Run
r=Run('/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_24.json')
for t in map(float,sys.argv[1:]):
    row=[]
    for p in sorted(r.players): q=r.at((p,0),t,2.5); row.append((r.n(p)[:8],q and tuple(round(v,1) for v in q)))
    b=r.at((r.boss[0],0),t,3); row.append(('BOSS',b and tuple(round(v,1) for v in b)))
    for k in sorted(k for k in r.pos if k[0] in r.core):
        v=r.pos[k]
        if v[0][0]-1<=t<=v[-1][0]+1: row.append(('core%s'%k[1],tuple(round(x,1) for x in v[0][1:3])))
    print(t,row)

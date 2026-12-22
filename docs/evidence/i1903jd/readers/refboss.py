import sys,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903jd/tree/docs/evidence/i1903dv')
from ref_geometry import Run,dist
for n in (19,20,21,22,23,24,25):
    r=Run(f'/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_{n}.json')
    print('+',n)
    tank={'Monk','Paladin','DeathKnight','DemonHunter'}
    for cyc in range(4):
        row=[]
        for t in (7,13,16,19,22,25.2,28.2,31,36,41,46,50,55,60):
            T=t+63.1*cyc
            if T>r.len: break
            b=r.at((r.boss[0],0),T,2.5); row.append(f"{t}:{'(%.0f,%.0f)'%b if b else '-'}")
        print('   c',cyc+1,' '.join(row))

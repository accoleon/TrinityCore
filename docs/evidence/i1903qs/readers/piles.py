from lib import *
import math,glob
SPOT={1235075:('bone',4261.8,-5261.9),1235072:('meat',4263.7,-5218.5),1235076:('mush',4217.9,-5235.4)}
ids=[f.split('/')[-1][:-5] for f in sorted(glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/*.json'))]
ok=Counter()
for i in ids:
    try:
        rf=load(i); p=rf.record['pulls'][0]; pos=rf.positions(); ac=rf.master()[0]
    except BaseException as e: continue
    boss=[k for k in pos if ac.get(int(k.split('.')[0]),{}).get('gameID')==241812]
    pts=sorted(q for k in boss for q in pos[k]); used=set()
    for e in rf.events('Casts','Enemies',p['fight_start_s'],p['fight_end_s']):
        a=e['abilityGameID']
        if e['type']=='begincast' and a in SPOT:
            t=rf.fs(e['timestamp']); before=[q for q in pts if q[0]<t-1.0]
            if not before: continue
            q=before[-1]; d={SPOT[s][0]:round(math.hypot(q[2]-SPOT[s][1],-q[1]-SPOT[s][2]),1) for s in SPOT if s not in used}
            near=min(d,key=d.get); used.add(a); ok[near==SPOT[a][0],len(d)]+=1
            print(rf.code[:4],rf.record['mythic_level'],round(t-p['fight_start_s'],1),SPOT[a][0],'' if near==SPOT[a][0] else 'NEAREST '+near,'age %.1f at (%.1f, %.1f)'%(t-q[0],q[2],-q[1]),d,'hp %.1f'%(100*q[4]/q[5]))
print(ok)

import sys,glob,math
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903iy/tree/docs/evidence/i1903dv')
from ref_geometry import Run,dist
for f in sorted(glob.glob('/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_*.json')+glob.glob('/home/accoleon/wowmidnight-runtime/evidence/i1903iy/pos/pos_*.json')):
    r=Run(f); spots=[]
    for e in r.ev:
        if e['dt']=='CastsE' and e['type']=='begincast' and e.get('abilityGameID')==1235623:
            t=r.t(e); spots.append((t+3,[q for q in (r.at((p,0),t,1.5) for p in r.players) if q]))
    for e in r.ev:
        if e.get('abilityGameID')==1235641 and e['type']=='damage' and e['dt'].startswith('DamageT'):
            t=r.t(e); i=e.get('sourceInstance') or 1; q=r.at((e['targetID'],0),t,1.2); c=(i-1)//5
            own=spots[c] if c<len(spots) else None
            print('+%d touch %.2f s, tornado %d, player %s'%(r.lvl,t,i,q), 'landed %.1f s earlier'%(t-own[0]) if own else '', 'yd from the spots of its cast:',sorted(round(dist(q,s),1) for s in own[1]) if own and q else None)

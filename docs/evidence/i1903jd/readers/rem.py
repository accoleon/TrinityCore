import sys,collections as C,json
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903jd/tree/docs/evidence/i1903dv')
from ref_geometry import Run
A=1235549
for n in range(14,26):
    f=f'/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_{n}.json'; r=Run(f); ab={a.get('gameID',a.get('id')):a.get('name') for a in r.d['abilities']}
    dis=[(r.t(e),e['targetID']) for e in r.ev if e['dt']=='DispelsF']; up={}
    for e in r.ev:
        if e['dt']!='DebuffsF' or e.get('abilityGameID')!=A: continue
        k=e['targetID']
        if e['type']=='applydebuff': up[k]=r.t(e)
        elif e['type']=='removedebuff' and k in up:
            s=up.pop(k);t=r.t(e)
            if t-s>15.5 or any(x[1]==k and abs(x[0]-t)<.3 for x in dis): continue
            w=[f"{ab.get(x['abilityGameID'])}({x['abilityGameID']})@{r.t(x)-t:+.1f}" for x in r.ev if x['dt']=='CastsF' and x['type']=='cast' and x['sourceID']==k and s-.2<=r.t(x)<=t+.3]
            deb=[f"{x['type'][:6]} {ab.get(x['abilityGameID'])}({x['abilityGameID']})" for x in r.ev if x['dt']=='DebuffsF' and x.get('targetID')==k and abs(r.t(x)-t)<.15 and x.get('abilityGameID')!=A]
            print(f"+{n} {r.n(k)} t={s} held {t-s:.1f} casts {w} deb {deb}")

# the 24 s before each wipe's first tank death: per 2 s the tank's lowest health %, damage taken % by source, healing by the healer %, the healer's and tank's casts, healer distance and rooted
import sys,collections
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903ho/work/readers')
from common import *
names={}
for P in parties():
    if P.o is None: continue
    D=[d for d in P.ev("feature='death' and type='died'") if d[1]==P.tank]
    if not D: continue
    t0=D[0][0]; heal=[g for g,n in P.names.items() if n[:4]=='Kuko' and n.endswith(P.suf)]
    print('==',P.suf,'tank died',round((t0-P.o)/1000)); H=heal[0] if heal else None
    tk=[r for r in P.ev("feature='damage' and type='taken'") if r[1]==P.tank and t0-24000<=r[0]<=t0+100]
    ev=[r for r in P.ev("feature='heal'") if t0-24000<=r[0]<=t0+100]
    cs=[r for r in P.ev("feature='cast' or (feature='rotation' and type='cast_verified')") if t0-24000<=r[0]<=t0+100]
    for b in range(-24,0,2):
        a=collections.Counter(); hp=None
        for r in tk:
            if b*1000<=r[0]-t0<(b+2)*1000+(100 if b==-2 else 0):
                q=r[5]; a[(q['source'] if q['source_entry'] else 'self')[:14]]+=q['damage']/q['max_hp']*100; v=q['hp']/q['max_hp']*100; hp=v if hp is None else min(hp,v)
        h=collections.Counter()
        for r in ev:
            q=r[5]
            if b*1000<=r[0]-t0<(b+2)*1000 and q.get('target_guid',P.tank)==P.tank and 'amount' in q: h[P.names.get(r[1],'?')[:4]]+=q['amount']
        def sp(g): return [str(r[5].get('spell_name') or r[5].get('spell')) for r in cs if r[1]==g and b*1000<=r[0]-t0<(b+2)*1000]
        print(b,'hp',hp and round(hp),'dmg',' '.join(f'{k}:{v:.0f}' for k,v in a.most_common(4)),'| tank',','.join(dict.fromkeys(sp(P.tank))),'| healer',','.join(dict.fromkeys(sp(H))) if H else '')

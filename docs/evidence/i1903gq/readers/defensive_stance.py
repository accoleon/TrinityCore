import sys; sys.path.insert(0,'/tmp/gq/gl')
from common import *
import re
for k in (24,22,21):
    d=pickle.load(open(f'/tmp/gq/ref-{k}.pkl','rb')); g=[i for i,p in d['players'].items() if 'Arms' in p['spec']][0]
    T=collections.defaultdict(list)
    for e in d['taken']:
        if e['targetID']==g: T[round(e['t'],2)].append(e)
    o=[]
    for e in d['abs']:
        if e['targetID']==g and e['abilityGameID']==386208:
            h=[x for x in T.get(round(e['t'],2),[]) if x['abilityGameID']==e['extraAbilityGameID']]
            if h and h[0].get('maxHitPoints'): x=h[0]; o.append((x['abilityGameID'],round(e['amount']/(x['amount']+(x.get('absorbed') or 0)),3),round((x['amount']+(x.get('absorbed') or 0))/x['maxHitPoints'],3)))
    n=[(round((x.get('amount',0)+(x.get('absorbed') or 0))/(x.get('maxHitPoints') or 1),2)) for v in T.values() for x in v if '386208.' in ('.'+(x.get('buffs') or '')) and not any(abs(e['t']-x['t'])<.02 and e['abilityGameID']==386208 for e in d['abs'])]
    print('log',k,len(o),sorted(o,key=lambda x:x[2])[:25]); print('   in stance, no such absorb: share of max health of the hit, largest',sorted(n)[-15:],len(n))
o=[];n_=[]
for n in P24:
    r=ours(n); g=[g for g,x in r.role.items() if x=='Arms'][0]
    for e in r.d['ev']:
        if e[2]=='damage/taken' and e[1]==g:
            m=re.search(r'386208:(\d+)',e[5]['absorbs']); a=e[5]['health_removed']+e[5]['absorbed']
            if m and a: o.append((e[5]['spell'],round(int(m[1])/a,3),round(a/e[5]['max_hp'],3)))
o.sort(key=lambda x:x[2]); print('ours',len(o),o[:12],o[len(o)//2:len(o)//2+8],o[-6:])
# soulcoil barriers outside uses (ally deaths)
for k in (25,24,23,22,21):
    d=pickle.load(open(f'/tmp/gq/ref-{k}.pkl','rb')); u=[t for t,_,a in d['casts'] if a==1291894]
    x=[(round(e['t'],1),e['type'],d['players'][e['targetID']]['spec']) for e in d['buffs'] if e['abilityGameID']==1307578 and e['type']!='removebuff' and not any(-.1<e['t']-t<4.5 for t in u)]
    print(k,'outside uses',x)

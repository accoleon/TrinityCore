import sys,collections as C,statistics as S,pickle;sys.path.insert(0,'readers')
from mj import load
A=C.defaultdict(list)
for r in pickle.load(open('../../i1903nu/logs.pkl','rb')):
    for e in r['taken']:
        g=e['targetID']
        if g in r['spec'] and e['abilityGameID'] in(1234681,1235125,1234734) and e['type']=='damage' and e.get('unmitigatedAmount') and not e.get('tick') and e.get('maxHitPoints'):
            b=e.get('buffs','').split('.')
            A[('LOG',r['spec'][g],e['abilityGameID'],'feint' if '1966' in b else '-')].append(((e['amount']+e.get('absorbed',0))/e['maxHitPoints'],e['unmitigatedAmount'],(e['amount']+e.get('absorbed',0))/e['unmitigatedAmount']))
for d in('no','po'):
  for P in load('../../i1903qc/work/'+d):
    if P['lv']!=24: continue
    for g,sp in P['mem'].items():
        F=[e[0] for e in P['ev'] if e[1]==g and e[2]=='rotation' and e[3]=='defensive_order' and e[4].get('spell')==1966]+[e[0]-e[4].get('read_ms',0)/1000 for e in P['ev'] if e[1]==g and e[2:4]==('rotation','cast_verified') and e[4].get('spell')==1966]
        for e in P['ev']:
            if e[1]==g and e[2:4]==('damage','taken') and e[4]['spell'] in(1234681,1235125,1234734) and e[4]['kind']=='spell' and e[4]['outcome']=='normal':
                q=e[4]; A[(d,sp,q['spell'],'feint' if any(0<=e[0]-t<=5.9 for t in F) else '-')].append(((q['damage']+q['absorbed'])/q['max_hp'],q['original'],1))
for k,v in sorted(A.items()): 
    if k[1] in('Subtlety','Arms','Elemental','Holy','Blood','Outlaw'): print(k,len(v),'frac %.2f (%.2f-%.2f)'%(S.median(x[0] for x in v),min(x[0] for x in v),max(x[0] for x in v)),'unmit %.0fk'%(S.median(x[1] for x in v)/1e3),'share %.2f'%S.median(x[2] for x in v))

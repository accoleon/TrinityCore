import sys,collections as C,pickle,statistics as S;sys.path.insert(0,'readers')
from mj import load
H=C.defaultdict(list)
for r in pickle.load(open('../../i1903nu/logs.pkl','rb')):
    sup=[e['t'] for e in r['bcast'] if e['abilityGameID']==1234233 and e['type']=='cast']
    for x in r['dispel']:
        if x.get('extraAbilityGameID')!=1234846: continue
        s=max([y for y in sup if y<=x['t']],default=None)
        if s is None: continue
        st=1
        for e in r['debuff']:
            if e['abilityGameID']==1234846 and e['targetID']==x['targetID'] and e['t']<=x['t']-.01 and e['t']>x['t']-13: st=e.get('stack',1) if e['type']!='removedebuff' else 0
        H[('log',x['abilityGameID'])].append((round(x['t']-s,1),st))
for d in('no','po'):
  for P in load('../../i1903qc/work/'+d):
    if P['lv']!=24: continue
    for nm,a,b,*_ in P['enc']:
        if 'Hoard' not in nm: continue
        sup=[]
        for e in P['ev']:
            if a<=e[0]<=b and e[2:4]==('damage','taken') and e[4]['spell']==1234734 and (not sup or e[0]-sup[-1]>12): sup.append(e[0]-1.4)
        for e in P['ev']:
            if a<=e[0]<=b and e[2:4]==('dispel','cast') and e[4]['aura']==1234846:
                s=max([y for y in sup if y<=e[0]],default=None)
                if s: H[(d,e[4]['spell'])].append((round(e[0]-s,1),1))
for k,v in H.items(): print(k,len(v),'after the cast: med %.1f'%S.median(x[0] for x in v),'within 6.5 s %d'%sum(x[0]<=6.5 for x in v),'stacks',C.Counter(x[1] for x in v))

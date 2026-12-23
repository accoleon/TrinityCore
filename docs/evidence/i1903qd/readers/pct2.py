import sys,json,collections as C;sys.path.insert(0,'readers')
from mj import load
for d in('no','po'):
  for P in load('../../i1903qc/work/'+d):
    m=P['mem'];ev=P['ev']
    for nm,a,b,*_ in P['enc']:
        if 'Hoard' not in nm: continue
        cs=[e for e in ev if a<=e[0]<=b and e[2]=='rotation' and e[3]=='cast_unverified' and e[4]['spell']==383013]
        for c in cs:
            t=c[0]
            print(d,P['s'],P['lv'],'pull+%.1f'%(t-a),[(round(x[0]-t,1),m.get(x[1],'?')[:4],x[3],x[4].get('why') or x[4].get('spell') or '', x[4].get('age_ms')) for x in ev if t-3<=x[0]<=t+10 and x[2]=='dispel' and x[4].get('aura')==1234846])

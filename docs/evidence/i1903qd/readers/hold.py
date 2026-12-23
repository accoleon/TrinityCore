import sys,collections as C,statistics as S;sys.path.insert(0,'readers')
from mj import load
HE={20473,25914,19750,82326,85673}
heals=[]
for d in('no','po'):
  rows=[];tick=[]
  for P in load('../../i1903qc/work/'+d):
    if P['lv']!=24: continue
    m=P['mem']; g=[k for k,v in m.items() if v=='Holy'][0]
    for nm,a,b,*_ in P['enc']:
        if 'Hoard' not in nm: continue
        E=[e for e in P['ev'] if a<=e[0]<=b+1]
        T=[e for e in E if e[2:4]==('damage','taken')]
        thr=[e for e in T if e[4]['spell']==1234734]
        sup=[]
        for e in thr:
            if not sup or e[0]-sup[-1]>12: sup.append(e[0]-1.4)
        H=[e for e in E if e[2:4]==('heal','done') and e[1]==g and e[4]['spell'] in HE]
        for s in sup:
            for e in H:
                if s+1.4<=e[0]<=s+6 and e[4]['target_max_hp']: 
                    hp=e[4]['target_hp_pct']; f=100*e[4]['effective']/e[4]['target_max_hp']
                    if m.get(int(e[4]['target_guid'][-8:],16))!='Blood' and hp-f<70: heals.append(f)
            last=max(x[0] for x in thr if s<=x[0]<=s+9)
            for e in E:
                if e[2:4]==('dispel','cast') and e[4]['spell']==4987 and e[4]['aura']==1234846 and s<=e[0]<last:
                    hp={}
                    for k in m:
                        q=[x for x in T if x[1]==k and x[0]<=e[0]] 
                        if q: hp[m[k]]=q[-1][4]['hp']/q[-1][4]['max_hp']*100
                    nxt=[x for x in T if e[0]<x[0]<=e[0]+3.5]
                    low=min(((x[4]['hp']/x[4]['max_hp']*100,m[x[1]]) for x in nxt if m.get(x[1])!='Blood'),default=None)
                    dead=[(m[x[1]],round(x[0]-e[0],1),round(x[4]['overkill']/x[4]['max_hp']*100)) for x in nxt if x[4].get('killed')]
                    rows.append((P['s'],round(e[0]-s,1),round(last-e[0],1),e[4]['target'][:4],'low',low and (round(low[0]),low[1]),'dead',dead))
  print(d,len(rows)); [print('  ',r) for r in rows]
print('direct heal on a hurt non tank during a burst, percent of max: n %d q25 %.0f median %.0f'%(len(heals),S.quantiles(heals,n=4)[0],S.median(heals)))

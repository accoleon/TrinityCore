"""rule.py: the refusals the changed rule lifts in the recorded keys, with the party's model as recorded and as all seconds of the stand teach it: the seconds the one fight saves over the two (kills only, and with the recorded wait between them) and the chances of a death added up, apart and together"""
import sys
from teach import *
from whole import ents,rows
W=.35; A5=.05
def alone(k,d,p,lv): return project(L,k,d,[T(lv,e) for e in p],2.)
def model(k,d,V,x0):
    if V is None: return d
    e=dict(d); m,a=fitat(V,x0); e['d1']=d['d1']/d['damage_mult']*m; e['aoe_exp']=a; return e
def pair(k,d,p,q,gap,lv,lim):
    x,y=alone(k,d,p,lv),alone(k,d,q,lv); ts=[T(lv,e,pack=1) for e in p]+[T(lv,e,arrive=gap,pack=2) for e in q]
    z=project(L,k,d,ts,2.+gap); ap=H(x['x'])+H(y['x']); add=1-math.exp(-max(0,H(z['x'])-ap)); w=max(x['x'],y['x']); tk=1-math.exp(-z['tank'])
    return x,y,z,ap,add,w,tk
CASES=[('at rest','30 + 31',30,31,5.,.25),('beside','32 + 33',32,33,8.,.20)]
for name in('recorded curve','curve of all seconds'):
    print('==',name)
    for how,t,n1,n2,gap,lim in CASES:
        for lv in(20,24):
            n=0;old=0;took=0;sv=[];H0=H1=0
            for k in sorted(F['DEC']):
                if F['LV'][k]!=lv or k not in FT: continue
                r=[(x0,d) for x0,d in FT[k][1] if d['route_pulls'].startswith(f'{n1}.0')]
                if not r: continue
                x0,d=r[0]; V=list(taught(k)) if name!='recorded curve' else None; e=model(k,d,V,x0); p,q=ents(n1),ents(n2)
                x,y,z,ap,add,w,tk=pair(k,e,p,q,gap,lv,lim); n+=1
                pas=z['x']<=lim and tk<=lim
                olds=pas or (how=='beside' and add<=A5 and tk<=lim and z['x']<=W); new=olds or (add<=A5 and tk<=lim and (z['x']<=W or w>W) and (how=='beside' or w>lim))
                old+=olds
                if new and not olds: took+=1; sv.append(x['kill']+y['kill']-z['kill']); H0+=ap; H1+=H(z['x'])
            print(' ',t,how,'+%d'%lv,'keys',n,'taken before',old,'newly taken',took,'seconds saved each %.0f'%(st.mean(sv) if sv else 0),'chances added up apart %.2f together %.2f'%(H0,H1))

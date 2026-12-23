"""merge.py: the packs of the causeway projected on their own and as one fight, with each recorded party's model"""
from plib import *
L=lib()
P30=[245146]; P31=[245145,245143,245190,245143]; P32=[245145,245143,245143,245190,245139]; P33=[245146,245146,245139]
def f(k,d,packs,gap=12.):
    ts=[];a=0.
    for i,p in enumerate(packs): ts+=[T(F['LV'][k],e,arrive=a,pack=i+1) for e in p]; a+=gap
    return project(L,k,d,ts,2.+gap*(len(packs)-1) if len(packs)>1 else 2.)
H=lambda x:-math.log1p(-min(x,.9999))
if __name__=='__main__':
    print({k for k in F['DEC']})
    for k in sorted(F['DEC']):
        o=[]
        for a,b,na,nb,g in((P30,P31,'30.0','31',5.),(P32,P33,'32.0','33',8.)):
            r=[d for t,d in F['DEC'][k] if d['route_pulls'].startswith(na)]
            if not r: continue
            d=r[0]; x,y,z=f(k,d,[a]),f(k,d,[b]),f(k,d,[a,b],g)
            o.append('%s: rec %.2f | %s alone %.2f (%.0f s) %s alone %.2f (%.0f s) together %.2f (tank %.2f, %.0f s) added %.2f'%(na,d['proj_death_chance'],na,x['x'],x['kill'],nb,y['x'],y['kill'],z['x'],1-math.exp(-z['tank']),z['kill'],1-math.exp(-max(0,H(z['x'])-H(x['x'])-H(y['x'])))))
        print(k,F['LV'][k],' || '.join(o))

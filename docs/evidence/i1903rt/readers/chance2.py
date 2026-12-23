"""chance2.py: every trash fight of our keys projected with the enemy Pick names: the base's Pick and the tree's (and the tree's with TANK_SHARE 0.6)"""
import sys; sys.path.insert(0,'/tmp/i1903rt/pl'); sys.path.insert(1,'/tmp/i1903rt')
from plib import *; import pick,worth
BASE='b20b9d23130'
V={'base':pick.build('base',BASE,old=True),'tree':pick.build('new'),'tank .6':pick.build('t6',subs=[('TANK_SHARE = 0.3;','TANK_SHARE = 0.6;')]),'base tank .6':pick.build('b6',BASE,subs=[('TANK_SHARE = 0.3;','TANK_SHARE = 0.6;')],old=True)}
def decide(k,t):
    v=[d for x,d in F['DEC'][k] if x<=t+.5 and d.get('d1')]; return v[-1] if v else None
def one(L,k,d,al,until):
    lv=F['LV'][k]; m=S.mean(F['MH'][k,x] for x in('Holy','Arms','Elemental','Subtlety')); L.member(m,mult(lv)/mult(24))
    return project(L,k,d,[T(lv,v[0],0,1,v[1],0) for v in al.values()],0.,until=until)
if __name__=='__main__':
    for tag in('rgb','rga','qzb','qza'):
        R=[]
        for k in worth.G[tag]:
            for t0,nx,al in worth.starts(k):
                d=decide(k,t0)
                if d: R.append((k,round(t0),al,{v:one(L,k,d,al,nx-t0 if nx<1e8 else 0.) for v,L in V.items()}))
        dth=lambda r:r['tank']+r['oth']
        print(tag,len(R),'fights |',' | '.join('%s: deaths a key %.3f (tank %.3f) kill s a key %.0f'%(v,sum(dth(r[3][v]) for r in R)/4,sum(r[3][v]['tank'] for r in R)/4,sum(max(0,r[3][v]['kill']) for r in R)/4) for v in V))
        for v in('tree','tank .6'):
            w=sorted(((r[3][v]['x']-r[3]['base']['x'],r) for r in R),key=lambda x:-x[0]); 
            print('  ',v,'chance up:',[('%s %d %.3f>%.3f'%(r[0],r[1],r[3]['base']['x'],r[3][v]['x'])) for a,r in w if a>.002][:12],'\n      down:',[('%s %d %.3f>%.3f'%(r[0],r[1],r[3]['base']['x'],r[3][v]['x'])) for a,r in w[::-1] if a<-.002][:12])

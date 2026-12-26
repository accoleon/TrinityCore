"""twins.py PKL...: the two Grizzled Warbringers of the causeway: health left of the second (percent) when the first dies, share of each member's damage on the pair that went to the first until then, and the seconds the second lived on; the creatures beyond the ten of the pack."""
import pickle,sys,statistics as st
from dmg import pulls
R=[]
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); P=[p for p in pulls(d) if not any(x['name']=='Loa Speaker Nanea' for x in p[2])]
    ks=sorted(((x['dead'],k,x) for k,x in d['cr'].items() if x['name']=='Grizzled Warbringer' and x['dead'] and sum(x['dmg'].values())>1e6 and x['first']>P[0][1]-1),key=lambda q:q[0])
    if len(ks)<2: print(d['name'],'fewer than two'); continue
    (t1,k1,x1),(t2,k2,x2)=ks[:2]
    dm={k1:{},k2:{}}
    for t,m,n,i,v,tg,_ in d['done']:
        if t<=t1 and tuple(tg) in dm: q=dm[tuple(tg)]; q[m]=q.get(m,0)+v
    left=100*(1-sum(dm[k2].values())/(x2['maxhp'] or 1)); R.append((left,t2-t1))
    print(d['name'][-8:],f"second has {left:.0f}% when the first dies, lives {t2-t1:.0f} s more | share on the first "+' '.join(f"{m[:4]} {dm[k1].get(m,0)/max(1,dm[k1].get(m,0)+dm[k2].get(m,0)):.2f}" for m in ('Arms','Subtlety','Elemental','Blood','Holy')),end='')
    ex=[x for p in P[1:] for x in p[2] if x['name'] not in ('Grizzled Warbringer',)]; print(' |',len(ex),'others',sorted({x['name'] for x in ex}) if len(ex)>8 else '')
print('median left',round(st.median(r[0] for r in R)),'% median later',round(st.median(r[1] for r in R),1),'s')

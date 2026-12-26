"""cause.py PKL...: per key the causeway fight: length, party damage a second by 10 s, share of it on the Grizzled Warbringers by member before the first small creature dies, when they join the pack and when both kinds end; then medians, with the fight seconds of stairs and causeway together."""
import pickle,sys,statistics as st
from dmg import pulls
S=[];L=[[],[]]
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); P=[p for p in pulls(d) if not any(x['name']=='Loa Speaker Nanea' for x in p[2])]
    if len(P)<2: print(d['name'],'pulls',len(P)); continue
    s=P[1][0]; e=max(p[1] for p in P[1:]); xs=[x for p in P[1:] for x in p[2]]; S.append(P[0][1]-P[0][0]+e-s)
    for i,ys in enumerate((P[0][2],xs)):
        w=[x['dead'] for x in ys if x['name']=='Grizzled Warbringer' and x['dead']]; r=[x['dead'] for x in ys if x['name']!='Grizzled Warbringer' and x['dead']]
        if w and r: L[i].append(max(w)-max(r))
    W={k for k,x in d['cr'].items() if x['name']=='Grizzled Warbringer'}
    sm=min(x['dead'] for x in xs if x['name']!='Grizzled Warbringer' and x['dead'])
    cur=[0]*20; by={}
    for t,m,n,i,v,tg,_ in d['done']:
        if s<=t<=e:
            cur[min(19,int((t-s)//10))]+=v
            if t<=sm: a=by.setdefault(m,[0,0]); a[1]+=v; a[0]+=v*(tuple(tg) in W)
    print(d['name'][-8:],f"{e-s:.0f}s n{len(xs)} hp {sum(x['maxhp'] or 0 for x in xs)/1e6:.0f}M first small +{sm-s:.0f} | M/s "+' '.join(f'{c/1e7:.1f}' for c in cur[:int((e-s)//10)+1])+' | on W '+' '.join(f"{m[:4]} {a/max(1,b):.2f}" for m,(a,b) in sorted(by.items(),key=lambda q:-q[1][1]))+' | W ends '+' '.join(f"{x['dead']-s:.0f}" for x in xs if x['name']=='Grizzled Warbringer' and x['dead'])+' small '+' '.join(f"{v:.0f}" for v in sorted(x['dead']-s for x in xs if x['name']!='Grizzled Warbringer' and x['dead'])))
print('fight seconds stairs+causeway median',round(st.median(S),1),'worst',round(max(S),1),'| Warbringer after the last other: stairs median',round(st.median(L[0]),1),'within 5 s',sum(x<=5 for x in L[0]),'causeway median',round(st.median(L[1]),1),'within 5 s',sum(x<=5 for x in L[1]),'of',len(L[1]))

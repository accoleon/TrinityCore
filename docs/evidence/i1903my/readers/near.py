# what happens in the last 1.5 s before each gap's start cast and in the 2.5 s after it, against the same window round non-gap finishers
import pickle,collections as C
G=C.Counter();N=C.Counter();ng=nn=0
for s in('aa','ac','ab','bb'):
    P=pickle.load(open(f'p/{s}.pkl','rb')); g=[k for k,v in P['mem'].items() if v=='Subtlety'][0]
    E=[e for e in P['ev'] if e[1]==g]
    cs=[(e[0]-e[4].get('read_ms',0)/1000,e[4]['spell'],e[4]['power_before']) for e in E if e[2:4]==('rotation','cast_verified')]
    w=[e[0] for e in E if e[2:4]==('damage','white')]
    for en in P['enc']:
        if not en[2] or not any(z in en[0] for z in('Hoard','Sentinel','Nalor')): continue
        for (a,x,_),(b,y,p) in zip(cs,cs[1:]):
            if not en[1]<=a<=en[2] or x!=196819: continue
            gap=3.5<b-a<25 and p>=80 and sum(a+1<t<b for t in w)/(b-a-1)>1
            if not gap and (b-a>2 or y!=53): continue
            S={(e[2],e[3],str(e[4].get('what') or '')[:20],str(e[4].get('spell',''))) for e in E if a-1.2<=e[0]<=a+1.3}
            if gap: ng+=1; G.update(S)
            else: nn+=1; N.update(S)
print('finisher then gap',ng,'finisher then Backstab at once',nn)
r=sorted(((G[k]/ng-N[k]/max(nn,1)),k,G[k],N[k]) for k in set(G)|set(N))
for z in r[-14:][::-1]+r[:14]: print(round(z[0],2),*z[1:])

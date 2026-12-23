import pickle,math,bisect,statistics as S,collections as C
gap=[];ok=[];rows=[]
for s in('aa','ac','ab','bb'):
    P=pickle.load(open(f'p/{s}.pkl','rb')); g=[k for k,v in P['mem'].items() if v=='Subtlety'][0]; tk=[k for k,v in P['mem'].items() if v=='Blood'][0]
    E=[e for e in P['ev'] if e[1]==g]; T=[(e[0],e[5],e[6]) for e in P['ev'] if e[1]==tk and e[5]]; tt=[x[0] for x in T]
    R=[(e[0],e[5],e[6]) for e in E if e[5]]; rt=[x[0] for x in R]
    def d(t):
        i=min(max(bisect.bisect(tt,t)-1,0),len(T)-1); j=min(max(bisect.bisect(rt,t)-1,0),len(R)-1)
        return math.dist(T[i][1:],R[j][1:]) if abs(T[i][0]-t)<1.2 and abs(R[j][0]-t)<1.2 else None
    cs=[(e[0]-e[4].get('read_ms',0)/1000,e[4]['spell'],e[4]['power_before']) for e in E if e[2:4]==('rotation','cast_verified')]
    w=[e[0] for e in E if e[2:4]==('damage','white')]
    for en in P['enc']:
        if not en[2]: continue
        for t,x,p in cs:
            if x==53 and en[1]<=t<=en[2] and d(t) is not None: ok.append(d(t))
        for (a,x,_),(b,y,p) in zip(cs,cs[1:]):
            if en[1]<=a<=en[2] and 3.5<b-a<25 and p>=80 and sum(a+1<t<b for t in w)/(b-a-1)>1:
                q=[d(a+1.6+.5*i) for i in range(int((b-a-1.8)/.5))]; q=[z for z in q if z is not None]; gap+=q
                if q and y==53: rows.append((round(b-a,1),round(S.median(q),1),d(b) and round(d(b),1)))
f=lambda L:(len(L),'median',round(S.median(L),1),'share > 9 yd',round(100*sum(z>9 for z in L)/len(L)),'%')
print('rogue-tank centre distance  in gaps',f(gap)); print('   at Backstab casts',f(ok))
print('per gap ended by Backstab: (length, median in gap, at the cast)',rows)

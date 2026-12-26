"""storm.py: Harsh Winter in the logs and ours: storms of the Avatar's life (ticks grouped), members struck, ticks a member, their size, share of the storm's seconds each class stands in it, and
whether the free dealers leave the Avatar while a tomb stands as a storm comes."""
from ev import *
from pair import pairs
import collections as C
L,O=allsets();N=[(d+S['label'],S) for d in('wc','wd') for S in base.keys(d)]
ids=C.Counter()
for n,S in L:
    for r in S['taken']:
        if 'Harsh Winter' in str(S['names'].get(r[4],'')): ids[r[4]]+=1
print('ids',ids);H=set(ids)
for lab,X in(('logs',L),('before',O),('wave',N)):
    T=C.defaultdict(list);by=C.defaultdict(list)
    for n,S in X:
        lo,hi,end=fight(S);v=sorted((r[0],r[1],r[5]+(r[6] or 0)) for r in S['taken'] if r[4] in H and lo-5<=r[0]<=end);st_=[]
        for t,g,a in v:
            if not st_ or t-st_[-1][1]>6: st_.append([t,t,C.Counter(),0])
            st_[-1][1]=t;st_[-1][2][g]+=1;st_[-1][3]+=a
        T['storms'].append(len(st_));T['pack s'].append(end-lo)
        P=[p[3] for p in pairs(S)]
        for s in st_:
            T['len'].append(s[1]-s[0]);T['members'].append(len(s[2]));T['ticks'].append(sum(s[2].values()));T['M'].append(s[3]/1e6)
            if P: T['start to nearest Pulverize'].append(min((p-s[0] for p in P),key=abs))
            for g,m in S['members'].items(): by[m[1] if m[2]!='tank' else 'tank'].append(s[2][g])
    print(lab,{k:(len(v),round(st.median(v),1),round(st.mean(v),1)) for k,v in T.items()})
    print('  ticks a storm by spec',{k:(len(v),round(st.mean(v),1)) for k,v in sorted(by.items(),key=lambda x:-len(x[1]))[:10]})

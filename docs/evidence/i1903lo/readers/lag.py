import pickle,collections as C
ev=pickle.load(open('refdmg.pkl','rb')); cs=pickle.load(open('refcast.pkl','rb'))
SS=sorted({t for t,s,*_ in ev if s==445579}); print(len(SS),'strikes')
P={12294:'MS',281000:'Execute',1269383:'Heroic Strike',1464:'Slam pressed',7384:'Overpower',845:'Cleave',167105:'CS',202168:'IV'}
import bisect
for s,n in P.items():
    ts=[t for t,i,*_ in cs if i==s]; H=C.Counter()
    for t in ts:
        for u in SS[bisect.bisect_left(SS,t-.001):bisect.bisect_right(SS,t+1.0)]: H[int((u-t)*20)/20]+=1
    print(n,len(ts),{k:H[k] for k in sorted(H)})
bl=sorted({t for t,s,*_ in ev if s==50622}); H=C.Counter()
for u in SS:
    i=bisect.bisect_right(bl,u+.001)
    if i and u-bl[i-1]<.8: H[int((u-bl[i-1])*20)/20]+=1
print('Bladestorm strike',len(bl),{k:H[k] for k in sorted(H)})

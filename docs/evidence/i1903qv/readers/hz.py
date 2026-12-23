import pickle,sys
from collections import defaultdict
D=sys.argv[1]
for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D}/{k}.pkl','rb'));o={}
    names={}
    for e in P['ev']:
        if e[2]=='avoid' and e[3]=='hazard' and e[4].get('caller')=='follow_stop' and e[4].get('what') not in('walk_round',):
            key=(e[1],e[4].get('what'));w=o.setdefault(key,[])
            if w and e[0]-w[-1][1]<2.5: w[-1][1]=e[0];w[-1][2]+=1
            else: w.append([e[0],e[0],1])
    print(k,[(str(a[0])[-3:],a[1],round(s),round(t-s,1),n) for a,w in o.items() for s,t,n in w if t-s>4])

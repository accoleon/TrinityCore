import pickle,sys
D='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p'
if len(sys.argv)>1: D=sys.argv[1]
from collections import defaultdict
for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D}/{k}.pkl','rb'));o=defaultdict(list)
    for e in P['ev']:
        if e[2]=='encounter' and e[3]=='arena_walk_in': o[(P['mem'].get(e[1],'?')[:4],e[4].get('encounter'))].append(e[0])
    r=[]
    for w,ts in o.items():
        s=[ts[0],ts[0],1]
        for t in ts[1:]+[1e9]:
            if t-s[1]<1.5: s[1]=t;s[2]+=1
            else:
                if s[1]-s[0]>=4: r.append((round(s[0]),w,round(s[1]-s[0],1),s[2]))
                s=[t,t,1]
    print(k,sum(x[2] for x in r),sorted(r))

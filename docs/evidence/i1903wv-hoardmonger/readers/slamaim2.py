"""slamaim2.py: the slams whose aim is one player beyond doubt (nearest within 0.03 rad, the next 0.12 rad or more off, all five placed), by role, with the binomial test against a draw from all five and from the four without the tank"""
import math,pickle,glob,sys,collections
sys.path.insert(0,'r')
from slamlog import *
R=pickle.load(open('slamlog.pkl','rb')); by=collections.defaultdict(list)
for r in R: by[r['rid']].append(r)
n=collections.Counter(); rank=collections.Counter(); kinds=collections.defaultdict(collections.Counter)
for rid,v in by.items():
    d=pickle.load(open(f'logs/{rid}.pkl','rb')); pl=d['players']; act=d['actors']
    BT=sorted(s for k in d['pos'] if k.split('.')[0].isdigit() and act.get(int(k.split('.')[0]),('',))[0]=='The Hoardmonger' for s in d['pos'][k]); tr={p:sorted(d['pos'].get(f'{p}.0',[])) for p in pl}
    for r in v:
        fs=[s for s in BT if r['t']+.4<=s[0]<=r['land']+.05]
        a=[]
        for p in pl:
            x=lin(tr[p],r['t'],3)
            if x: a.append((dif(math.atan2(x[1]-fs[-1][2],x[0]-fs[-1][1]),fs[-1][3]),math.dist(x,fs[-1][1:3]),pl[p]['role']))
        a.sort()
        if len(a)<5 or a[0][0]>.03 or a[1][0]<.12: continue
        n[a[0][2]]+=1; kinds[r['ab']][a[0][2]]+=1
        rank[sorted(a,key=lambda q:q[1]).index(a[0])+1]+=1
N=sum(n.values()); print('clear aims',N,dict(n),{k:dict(v) for k,v in kinds.items()}); print('rank of the aimed by distance to the boss, 1 = nearest',dict(sorted(rank.items())))
b=lambda k,N,p:sum(math.comb(N,i)*p**i*(1-p)**(N-i) for i in range(k+1))
print('tank',n['tank'],'or fewer of',N,'if one of five is drawn: p',b(n['tank'],N,.2)); M=N-n['tank']; h=n['healer']
print('healer',h,'of',M,'without the tank; or fewer/more if one of four is drawn: p',b(h,M,.25),1-b(h-1,M,.25))

"""rotten.py: Rotten Supplies 1297699 in the logs: players hit by one strike, how far the hit and the unhit stand from the Thornclaw Gatherer that threw, and the gap between strikes"""
import pickle,glob,math,collections,statistics as S
N=collections.Counter();H=[];U=[];G=[]
for f in sorted(glob.glob('logs/*.pkl')):
    d=pickle.load(open(f,'rb')); pl=d['players']
    tr={k:sorted((s[0],s[1],s[2]) for s in v) for k,v in d['pos'].items()}
    def at(k,t):
        q=min(tr.get(k,[]),key=lambda q:abs(q[0]-t),default=None); return q if q and abs(q[0]-t)<=1.5 else None
    by=collections.defaultdict(list)
    for e in d['DamageTaken']:
        if e.get('abilityGameID')==1297699 and e['targetID'] in pl: by[e['sourceID'],e.get('sourceInstance',0)].append((e['t'],e['targetID']))
    for (s,i),v in by.items():
        v.sort(); g=[]
        for t,p in v:
            if g and t-g[-1][0]<1.6 and p not in g[-1][1]: g[-1][1].add(p)
            else: g.append((t,{p}))
        G+= [round(b[0]-a[0],1) for a,b in zip(g,g[1:])]
        for t,ps in g:
            N[len(ps)]+=1; a=at(f'{s}.{i}',t)
            if a:
                for p in pl:
                    q=at(f'{p}.0',t)
                    if q: (H if p in ps else U).append(math.dist(a[1:],q[1:]))
q=lambda v:(len(v),round(S.median(v),1),[round(x) for x in S.quantiles(v,n=10)],round(max(v)))
print('players a strike',N); print('hit yd',q(H)); print('unhit yd',q(U)); print('gap',q(G))

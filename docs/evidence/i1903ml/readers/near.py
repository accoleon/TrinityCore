"""near.py WORKDIR : at each drop of Echoing Maul, the yards from the bearer to the nearest other member and to the nearest standing drop."""
import pickle,sys,math,collections as C,statistics as S
from pathlib import Path
from drops import sampler
R,O=pickle.load(open(Path(sys.argv[1])/'bosses.pkl','rb')); G=C.defaultdict(list); A=C.defaultdict(list); B=C.defaultdict(list); hits=C.Counter()
for x in R+O:
    if x['boss']=='Nalorakk': G[x['side'],x['run'],x.get('enc')].append(x)
for k,v in G.items():
    f={id(x):sampler(x['pos']) for x in v}; ev=[]
    for x in v:
        last=-99
        for e in x['taken']:
            if e[2]==1242887 and e[0]-last>6: ev.append((e[0],x)); last=e[0]
    ev.sort(key=lambda z:z[0]); old=[]; now=-99; new=[]
    for t,x in ev:
        if t-now>6: old=(old+new)[-9:]; new=[]
        now=t; p=f[id(x)](t)
        if not p: continue
        d=[math.dist(p,q) for y in v if y is not x for q in [f[id(y)](t)] if q]
        g=(k[0],'tank' if x['spec'] in('Blood','Brewmaster') else 'heal' if x['spec'] in('Holy','Restoration') else 'ranged' if x['spec']=='Elemental' else 'melee')
        if d: A[g].append(min(d))
        if old: B[g].append(min(math.dist(p,q) for q in old))
        new.append(p)
q=lambda v:' '.join(f'{S.quantiles(v,n=20)[i]:.1f}' for i in(1,4,9,14,18)) if len(v)>4 else v
for g in sorted(A): print(g,len(A[g]),'nearest member p10 25 50 75 95',q(A[g]),'| earlier drop',q(B[g]))

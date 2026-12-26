"""tgt.py PKL...: per pull, each member's damage by creature (M), cumulative time on the last creature alone."""
import pickle,sys,collections as C
from dmg import pulls
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); print('==',d['name'],d['level'])
    if d['side']=='log':
        N={}
        for k,x in d['cr'].items(): N[k]=x['name']
    else: N={(u,0):n for u,(n,e) in d['unit'].items()}
    for s,e,xs in pulls(d)[:-1]:
        g=C.defaultdict(C.Counter)
        for t,m,n,i,v,tg,_ in d['done']:
            if s<=t<=e: g[(N.get(tg,'?'+str(tg)),tg)][m]+=v
        print(f'  pull +{s-d["a"]:.0f} {e-s:.0f} s')
        for k,v in sorted(g.items(),key=lambda q:-sum(q[1].values())):
            if sum(v.values())>3e5: print(f"     {k[0][:22]:22s} {str(k[1]):12s} {sum(v.values())/1e6:6.1f}: "+' '.join(f"{m[:5]} {x/1e6:.1f}" for m,x in v.most_common()))

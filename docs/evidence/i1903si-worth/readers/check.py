#!/usr/bin/env python3
"""check.py LOGS.pkl [--until S] [--route R,R] NAME=PRESSES.pkl...: by specialization, presses a minute of fight of the own defensives and group cooldowns over the logs'
(wanted .75 to 1.33), and what a press took off over the logged press's (wanted .85): the logged rate of each ability weighs its mean, so a different mix does not count.
Fight minutes to second S are the whole key's, by the share of the key's strikes' seconds: a key is cut only when it ran past S."""
import pickle,sys,collections as C,statistics as S
K=('own','group','absorb','immune')
a=sys.argv[1:]; until=1e9; rt=None
for o in('--until','--route'):
    if o in a:
        i=a.index(o); v=a[i+1]; del a[i:i+2]
        if o=='--until': until=float(v)
        else: rt=set(v.split(','))
def load(p,cut=1e9,rt=None):
    T=C.defaultdict(float); P=C.defaultdict(list)
    for k,rows in pickle.load(open(p,'rb')):
        if rt and k['route'] not in rt: continue
        f=k['fight']/60*min(1,cut/max(1,k['end']))
        for s in k['spec'].values(): T[s]+=f
        for r in rows:
            if r['t']<=cut and r['k'] in K: P[r['spec'],r['n']].append(r['off']+r['ab']+(r['he'] if r['k']!='immune' else 0))
    return T,P
LT,LP=load(a[0]); O=[(x.split('=')[0],load(x.split('=')[1],until,rt)) for x in a[1:]]
print('specialization'.ljust(22)+'  '.join(f"{n:>9} rate  worth" for n,_ in O))
for s in sorted({s for _,(T,_) in O for s in T}):
    if not LT.get(s): print(s.ljust(22),'no log'); continue
    row=s.ljust(22); lr=sum(len(v) for (q,_),v in LP.items() if q==s)/LT[s]
    for n,(T,P) in O:
        if not T.get(s): row+=' '*24; continue
        r=sum(len(v) for (q,_),v in P.items() if q==s)/T[s]; num=den=0
        for (q,n_),v in LP.items():
            o=P.get((q,n_))
            if q==s and o and S.mean(v)>1: num+=len(v)*S.mean(o); den+=len(v)*S.mean(v)
        ok='*' if .75<=r/lr<=1.33 else ' '; row+=f"{r/lr:14.2f}{ok} {num/den if den else 0:6.2f}{'*' if den and num/den>=.85 else ' '}"
    print(row)

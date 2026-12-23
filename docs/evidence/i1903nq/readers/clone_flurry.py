#!/usr/bin/env python3
"""clone_flurry.py PICKLE: the Shadow Clone's Eviscerate 1269205 with three or more creatures struck within 2 s: whether Nimble Flurry copies it, by the finisher it repeats
(Coup de Grace strikes within 1.5 s or none), the quotient, and its share of Nimble Flurry's damage."""
import sys, pickle, collections as C, bisect, statistics as S
D = pickle.load(open(sys.argv[1],'rb')); spec='Rogue-Subtlety'
for g, ps in (('logs',[X[spec] for r,X in D['ref'].items() if spec in X]),('ours',[X[spec] for k,X in D['ours'].items() if k[0]==3 and spec in X])):
    R=C.defaultdict(list); tot=0; cl=0; w813=[0,0]
    for p in ps:
        d=sorted(p['d']); ts=[x[0] for x in d]; tot+=sum(x[2] for x in d if x[1]==459497)
        for x in d:
            if x[1]!=1269205 or not x[2]: continue
            v=d[bisect.bisect_left(ts,x[0]-2):bisect.bisect_right(ts,x[0]+2)]; n=len({y[4] for y in v})
            coup=any(y[1] in (462241,462242,462243) and abs(y[0]-x[0])<1.5 for y in v); ev=any(y[1]==196819 and abs(y[0]-x[0])<1 for y in v)
            c=[y[2] for y in d[bisect.bisect_left(ts,x[0]-.05):bisect.bisect_right(ts,x[0]+.05)] if y[1]==459497]
            m=C.Counter(round(y/50) for y in c if .3<y/x[2]<.75)
            k=max(m.values()) if m else 0
            if n>=3: R[('coup' if coup else 'eviscerate' if ev else 'neither')].append((k, S.median([y/x[2] for y in c if .3<y/x[2]<.75]) if k else 0))
            if m: cl+=sum(y for y in c if .3<y/x[2]<.75)
    print(g, f'clone copies are {cl/tot*100:.1f}% of Nimble Flurry')
    for k,v in R.items(): print('  ',k,len(v),'with copies',sum(a>1 for a,_ in v),'median copies',S.median([a for a,_ in v]),'quotient',S.median([q for a,q in v if a>1] or [0]))

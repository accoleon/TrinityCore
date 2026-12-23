#!/usr/bin/env python3
"""clone_hit.py PICKLE: the Shadow Clone's Eviscerate 1269205 against the finisher it repeats, both without a critical hit (criticals halved): quotient by finisher; clones a finisher."""
import sys, pickle, collections as C, bisect, statistics as S
D = pickle.load(open(sys.argv[1],'rb')); spec='Rogue-Subtlety'
for g, ps in (('logs',[X[spec] for r,X in D['ref'].items() if spec in X]),('ours',[X[spec] for k,X in D['ours'].items() if k[0]==3 and spec in X])):
    q=C.defaultdict(list); n=C.Counter(); cl=C.Counter(); am=C.defaultdict(list)
    for p in ps:
        by=C.defaultdict(list)
        for x in p['d']:
            if x[1] in (196819,1269205,462241,462242,462243,328082) and x[2]: by[x[4]].append(x)
        for v in by.values():
            v.sort(key=lambda x:x[0]); ts=[x[0] for x in v]
            for x in v:
                if x[1]==196819: n['evis']+=1
                if x[1]==462241: n['coup']+=1
                if x[1]!=1269205 or x[6]: continue
                w=v[bisect.bisect_left(ts,x[0]-1.3):bisect.bisect_right(ts,x[0]+1.3)]; a=x[2]/(2 if x[3] else 1)
                c=[y for y in w if y[1] in (462241,462242,462243)]; e=[y for y in w if y[1]==196819 and y[0]<=x[0]+.02 and x[0]-y[0]<.9]
                if c: 
                    cl['coup']+=1; am['coup'].append(a)
                    for y in c: q[('coup',y[1])].append(a/(y[2]/(2 if y[3] else 1)))
                    q['coup delay'].append(x[0]-min(y[0] for y in c))
                elif e: cl['evis']+=1; am['evis'].append(a); q['evis'].append(a/(e[-1][2]/(2 if e[-1][3] else 1))); q['evis delay'].append(x[0]-e[-1][0])
                else: cl['alone']+=1
    print(g,{k:f"{cl[k]}/{n[k]} = {cl[k]/max(1,n[k])*100:.0f}%" for k in ('evis','coup')},'alone',cl['alone'],{k:round(S.median(v)/1e3) for k,v in am.items()},{str(k):[round(z,2) for z in S.quantiles(v,n=4)] for k,v in q.items()})

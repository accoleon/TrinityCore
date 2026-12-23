"""coup_evis.py PICKLE: quotient of noncritical Coup strike 1 and the nearest noncritical Eviscerate on the same boss within 4 s; and of the clones each"""
import sys, pickle, collections as C, bisect, statistics as S
D = pickle.load(open(sys.argv[1],'rb')); spec='Rogue-Subtlety'; BO={241812,244100,246404}
for g, ps in (('logs',[X[spec] for r,X in D['ref'].items() if spec in X]),('ours',[X[spec] for k,X in D['ours'].items() if k[0]==3 and spec in X])):
    Q=C.defaultdict(list)
    for p in ps:
        v=sorted(x for x in p['d'] if x[1] in (196819,462241,1269205,328082,462244) and x[2] and not x[3] and not x[6] and x[5] in BO)
        ev=[x for x in v if x[1]==196819]; ts=[x[0] for x in ev]; co=[x for x in v if x[1]==462241]
        for x in v:
            if not ev: break
            w=[e for e in ev if abs(e[0]-x[0])<5 and e is not x]
            if not w: continue
            e=min(w,key=lambda e:abs(e[0]-x[0]))
            if x[1]==1269205:
                near=[c for c in co if 0<x[0]-c[0]<1]; par=[e2 for e2 in ev if .3<x[0]-e2[0]<.8]
                Q['clone of coup' if near else 'clone of eviscerate' if par else 'clone, no parent seen'].append(x[2]/e[2])
            else: Q[x[1]].append(x[2]/e[2])
        ch=C.Counter()
    print(g)
    for k,v in Q.items():
        if len(v)>4: print('  ',k,len(v),[round(z,2) for z in S.quantiles(v,n=8)])

"""share of the creatures a Primal Wrath hit whose next Rip tick (within 2.5 s) follows, refs and ours, by creatures hit"""
import sys
from lib import *
for nm,rs in (('refs',ref_runs('Feral')),('ours',our_runs('Feral'))):
    A=defaultdict(lambda:[0,0,0])
    for q in rs:
        pw=defaultdict(set); rip=defaultdict(list)
        lastd={}
        for x in sorted(q.dmg): lastd[x[3]]=x[0]
        t0=-9
        for x in sorted(q.dmg):
            if x[1]==285381:
                if x[0]-t0>.5: t0=x[0]
                pw[t0].add(x[3])
            if x[1]==1079: rip[x[3]].append(x[0])
        for t,g in pw.items():
            g={k for k in g if lastd[k]>t+2.5}
            if len(g)<3: continue
            b=bin_of(max(5,len(g))); A[b][0]+=len(g); A[b][1]+=sum(any(t<y<=t+2.5 for y in rip[k]) for k in g); A[b][2]+=1
    print(nm,{k:(v[2],round(v[1]/v[0],3)) for k,v in sorted(A.items())})

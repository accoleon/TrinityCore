"""share.py NAME=PRESSES.pkl...: over whole keys, by specialization and ability: presses, and the share of the key each stood ready in the keys that press it, by the recovery in defs.py."""
import pickle,sys,collections as C
from defs import D
for a in sys.argv[1:]:
    n,f=a.split('='); R=C.defaultdict(lambda:[0,0.0,0.0])
    for k,rows in pickle.load(open(f,'rb')):
        P=C.defaultdict(list)
        for r in rows: P[r['spec'],r['m'],r['n']].append(r)
        for (s,m,b),v in P.items():
            cd=D[v[0]['b']]['cd']; t=sorted(r['t'] for r in v); busy=sum(min(cd,y-x) for x,y in zip(t,t[1:]+[k['end']]))
            x=R[s,b]; x[0]+=len(v); x[1]+=k['end']-busy; x[2]+=k['end']
    print('##',n)
    for (s,b),x in sorted(R.items()): print(f"{s:20} {b:26} {x[0]:5} presses, ready {x[1]/x[2]:.2f}")

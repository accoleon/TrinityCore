#!/usr/bin/env python3
"""ability.py LOGS.pkl NAME=PRESSES.pkl...: presses a minute of fight by specialization and ability, the logs' and each set's over the logs' (* within .75 to 1.33)."""
import pickle,sys,collections as C
K=('own','group','absorb','immune','external')
def load(p):
    T=C.Counter(); P=C.Counter()
    for k,rows in pickle.load(open(p,'rb')):
        for s in k['spec'].values(): T[s]+=k['fight']/60
        for r in rows:
            if r['k'] in K: P[r['spec'],r['n'],r['k']]+=1
    return T,P
LT,LP=load(sys.argv[1]); O=[(a.split('=')[0],*load(a.split('=')[1])) for a in sys.argv[2:]]
own={s for _,T,_ in O for s in T}
print('specialization, ability, kind'.ljust(62),'logs/min',*(n.rjust(8) for n,_,_ in O))
for q in sorted({q for _,_,P in O for q in P}|{q for q in LP if q[0] in own}):
    l=LP[q]/LT[q[0]] if LT[q[0]] else 0; row=', '.join(q).ljust(62)+f'{l:9.3f}'
    for _,T,P in O:
        r=P[q]/T[q[0]] if T[q[0]] else 0; x=r/l if l else 0; row+=f"{x:8.2f}{'*' if .75<=x<=1.33 else ' '}" if l else f'{r:7.3f}/m'
    print(row)

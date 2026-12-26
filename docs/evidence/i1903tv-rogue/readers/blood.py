"""blood.py DB: the Blood Death Knight's damage in the first 20 s at the ridge's stand, by spell: hits and M, the logs against ours (medians)."""
from ourrogue import *
import statistics as st,subprocess
def by(S,t0,g):
    o=C.defaultdict(lambda:[0,0]);u=set()
    for d in S['dmg']:
        if d[1]==g and 0<=d[0]-t0<20 and d[5]>0: o[d[4]][0]+=1;o[d[4]][1]+=d[5]/1e6;u.add(d[2])
    return o,len(u)
def show(L,name):
    ids={k for o,_ in L for k in o};print(name,'n',len(L),'total %.1f'%st.median(sum(x[1] for x in o.values()) for o,_ in L),'targets',st.median(n for _,n in L))
    for k in sorted(ids,key=lambda k:-st.mean(o.get(k,[0,0])[1] for o,_ in L))[:14]: print(f"   {k:8} hits {st.median(o.get(k,[0,0])[0] for o,_ in L):5} M {st.median(o.get(k,[0,0])[1] for o,_ in L):.2f}")
def tank(S): return S.get('tank')
A=[]
for run in RUNS:
    S=load(run)
    if 'spec' in S and tank(S) and 'lood' not in str(S['spec'].get(tank(S))): continue
    for t0,n in anchors(S):
        if n=='Ridge': A.append(by(S,t0,S['tank']));
        if n=='Ridge' and run=='22980036': show([A[-1]],'log 22980036')
show(A,'logs with a Blood tank')
for db in sys.argv[1:]: show([by(S,t0,S['tank']) for S in oload(db) for t0,n in oanchors(S) if n=='Ridge'],db)

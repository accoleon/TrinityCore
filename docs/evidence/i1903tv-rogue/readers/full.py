"""full.py DB...: The Hoardmonger in the keys whose pack came with him (five creatures or more struck in his first 10 s): M of the Rogue, the Arms Warrior and the party in 10, 20 and 40 s, medians."""
from ourrogue import *
import statistics as st
for db in sys.argv[1:]:
    Q=[]
    for S in oload(db):
        for t0,n in oanchors(S):
            if n!='The Hoardmonger': continue
            if len({x[2] for x in S['dmg'] if 0<=x[0]-t0<10 and x[5]>0})<5: continue
            ar=next((g for g,m in S['mem'].items() if m[1]==71),None);D=lambda L,g=None:float('nan') if g==-1 else sum(x[5] for x in S['dmg'] if 0<=x[0]-t0<L and (g is None or x[1]==g))/1e6
            Q.append([D(L,g) for g in(S['g'],ar or -1,None) for L in(10,20,40)]);print(os.path.basename(db),S['run'],[round(x,1) for x in Q[-1]])
    if Q: print('##',os.path.basename(db),len(Q),'Rogue 10/20/40 s, Arms, party:',[round(st.median(x[i] for x in Q),1) for i in range(9)])

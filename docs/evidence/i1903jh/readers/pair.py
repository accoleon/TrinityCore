"""pair.py RUN..: members' yards from the tank at +0, +5, +10 of the stand and creature hits on them, the gathers of route pulls 10 and 11 together, of 11 alone, and all by level"""
from common import *; from stands import gathers
import statistics as st
for run in sys.argv[1:]:
    A=C.defaultdict(lambda:([],[],[])); N=C.Counter()
    for (R,s),P in load(run).items():
        ro=roles(P); G={v:g for g,v in ro.items()}; lv='+24' if s[0] in 'wzxy' else '+20'
        for q in gathers(P):
            if not q.get('S'): continue
            rp={x.split('.')[0] for x in str(q.get('rp')).split(',')}; ks=['all '+lv]
            if {'10','11'}<=rp: ks.append('10+11')
            elif '11' in rp and '12' not in rp: ks.append('11')
            for k in ks:
                N[k]+=1
                for i,dt in enumerate((0,5000,10000)):
                    for m in('heal','feral','arms','rogue'):
                        v=d2(at(P,G[m],q['S']+dt),at(P,G['tank'],q['S']+dt))
                        if v==v: A[k][i].append(v)
    for k in sorted(A): print(run,k,'gathers',N[k],'median yd',[round(st.median(v),1) for v in A[k]],'members >25 yd at +5',sum(v>25 for v in A[k][1]),'at +10',sum(v>25 for v in A[k][2]),'of',len(A[k][1]))

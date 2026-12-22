"""g1.py RUN..: +24 parties, first 200 s after the first stand: each stand of route pulls 5 to 8: how far the tank moves after it, the healer's yards from it, the seconds the healer moves (>3 yd in a second), member_to_puller rows a member, casts of the healer"""
from common import *; from stands import gathers
for run in sys.argv[1:]:
    for (R,s),P in load(run).items():
        if s[0] not in 'wzxy': continue
        ro=roles(P); G={v:g for g,v in ro.items()}; T0=P['T0']
        def span(a,b):
            mv=C.Counter(); far=0
            for t in range(a,b,1000):
                for m in('heal','feral','arms','rogue','tank'):
                    p,q=at(P,G[m],t),at(P,G[m],t+1000)
                    if p and q and d2(p,q)>3: mv[m]+=1
                h,k=at(P,G['heal'],t),at(P,G['tank'],t); far+=bool(h and k and d2(h,k)>25)
            return dict(mv),far
        n=C.Counter(); ks=C.Counter()
        for t,g,k,p,x,y in P['ev']:
            if T0+55000<=t<=T0+130000:
                if k=='pull.chain' and 'member_to_puller' in p: n[ro[g]]+=1
                if ro[g]=='heal' and k.split('.')[0] in('heal','rotation','cast'): ks[k]+=1
        mv,far=span(T0+55000,T0+130000)
        print(run,s,'moving s of 75',mv,'healer >25 yd s',far,'to puller',dict(n),dict(ks.most_common(4)))

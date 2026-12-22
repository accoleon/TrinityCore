"""Landed white swings a minute of the Outlaw: seconds in which it swings (a swing within 1.25 s) and the rate inside them; the refs' missed swings (0) are left out."""
from common import *; import sys
def go(s,N):
    h,big,W=crowd(s)
    if not W: return None
    S=set(range(W[0][0],W[0][0]+N)) if N else {q for a,b in W for q in range(a,b) if q in big}
    p=[q for q,v in s['who'].items() if v=='Outlaw']
    if not p: return None
    p=p[0]; S={q for q in S if alive(s,p,q+.5)}
    # one creature a swing: a copy lands with the swing at another creature within 0.015 s
    w=[];
    for r in s['D']:
        if r[1]==p and r[6] and r[4]>0:
            w.append(r[0])
    act={q for q in S if any(abs(t-q-.5)<1.5 for t in w)}
    n=sum(1 for t in w if int(t) in act)
    # nearest opposite: gaps under 0.2 s
    g=[b-a for a,b in zip(w,w[1:])]
    return len(S),len(act),n,sum(1 for x in g if x<.19 and x>.02)/len(g)
for N in(34,60,0):
    for nme,side in(('refs',refs()),('ours',ours(*sys.argv[1:]))):
        T=[go(s,N) for s in side]; T=[t for t in T if t]
        a,b,n=(sum(t[i] for t in T) for i in range(3))
        print(N or 'crowd',nme,'living s',a,'swinging %.2f'%(b/a),'landed/min while swinging %.0f'%(60*n/b),'gaps .02-.19: %.2f'%st.mean(t[3] for t in T),[(t[0],round(t[1]/t[0],2),round(60*t[2]/t[1])) for t in T])

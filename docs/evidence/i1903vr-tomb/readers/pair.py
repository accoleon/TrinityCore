"""pair.py: tombs a Pulverize follows (landing 4 to 9 s after the root): each member's root, its way out, the hit."""
from ev import *
from sec import at
from pulv import av
import math
def pairs(S):
    lo,hi,end=fight(S);A=av(S)
    for w,ms in waves(S):
        if not lo-2<=w<=hi: continue
        b=next((x for x in casts(S,1240280) if w-1<=x<=w+5),None)
        if b is None: continue
        land=next((e[0] for e in S['enemy'] if e[2]==1240280 and e[1]=='cast' and 0<e[0]-b<6),None) if 'enemy' in S else None
        if land is None: land=next((r[0] for r in S['taken'] if r[4]==1240280 and 0<r[0]-b<6),b+3.6)
        yield w,ms,b,land,A
if __name__=='__main__':
    L,O=allsets()
    q=lambda v,f:sorted(v)[int(f*len(v))] if v else 0
    for nm,X in(('log',L),('our',O)):
        T=C.defaultdict(list);n=0
        for name,S in X:
            for w,ms,b,land,A in pairs(S):
                n+=1;row=[]
                for g in S['members']:
                    if g==S['tank']: continue
                    d=lambda t:math.dist(at(S,g,t),at(S,A,t)) if at(S,g,t) and at(S,A,t) else None
                    D=[d(w-3),d(w),d(b),d(land)];held=ms.get(g);hit=any(r[4]==1240280 and r[1]==g and abs(r[0]-land)<1 for r in S['taken'])
                    dr=[r[0] for r in S['taken'] if r[1]==g and r[4]==1241464 and w-1<=r[0]<land-.2]
                    row.append((S['members'][g][1].split('-')[-1] if '-' in str(S['members'][g][1]) else S['members'][g][1],[round(x) if x is not None else None for x in D],len(dr),'HIT' if hit else ''))
                    T['mem'].append(1);T['rooted'].append(bool(held));T['hit'].append(hit)
                    for i,k in enumerate(('d-3','d0','dbeg','dland')):
                        if D[i] is not None: T[k].append(D[i])
                    if held:T['ticks'].append(len(dr));T['in12'].append(D[1] is not None and D[1]<=12);T['late'].append(bool(dr) and land-dr[-1]<2.6)
                print(name,round(w),'cast +%.1f land +%.1f'%(b-w,land-w),*row)
        print(nm,'pairs',n,'fights',len(X),{k:(round(st.mean(v),2),round(q(v,.5),1),round(q(v,.9),1)) for k,v in T.items()})

"""tomb.py: how the tombs a Pulverize follows are broken: seconds of standing, damage a second on them, who strikes, the way out."""
from ev import *
from sec import at
from pair import pairs
import math
L,O=allsets();q=lambda v,f:sorted(v)[int(f*len(v))] if v else 0
nm_=lambda S,g:str(S['members'][g][1]).split('-')[-1]
for lab,X in(('log',L),('our',O)):
    T=C.defaultdict(list);by=C.Counter();bys=C.Counter();sp=C.Counter();N=0;away=C.defaultdict(list)
    for name,S in X:
        for w,ms,b,land,A in pairs(S):
            N+=1
            tb=C.defaultdict(list)
            for r in S['dealt']:
                if r[3]==246591 and w-1<=r[0]<=land+4: tb[r[2]].append(r)
            for u,rs in tb.items():
                tot=sum(r[5] for r in rs);last=rs[-1][0]
                T['sum'].append(tot/1e6);T['end'].append(last-w);T['endToLand'].append(land-last);T['first'].append(rs[0][0]-w);T['open'].append(last>land-2.5);T['over'].append(last>land-.2)
                T['dealers'].append(len({r[1] for r in rs}))
            T['tombs'].append(len(tb))
            for s in range(0,6):
                T[f'dps{s}'].append(sum(r[5] for rs in tb.values() for r in rs if w+s<=r[0]<w+s+1)/1e6/max(1,len(tb)))
            for rs in tb.values():
                for r in rs: by[nm_(S,r[1])]+=r[5];sp[(S['names'].get(r[4],r[4]) if S['names'] else r[4])]+=r[5]
            for g in S['members']:
                if g==S['tank']: continue
                for x in(-4,-3,-2.5,-2,-1.5,-1,-.5,0):
                    p,a=at(S,g,land+x),at(S,A,land+x)
                    if p and a: away[x].append(math.dist(p,a)>9)
    print(lab,'waves',N,{k:(round(st.mean(v),2),round(q(v,.5),2),round(q(v,.9),2)) for k,v in T.items()})
    tot=sum(by.values());print('  by',[(k,round(v/tot,2)) for k,v in by.most_common(9)]);print('  spells',[(k,round(v/tot,3)) for k,v in sp.most_common(14)])
    print('  share of members outside 9 yd before the landing',{k:round(st.mean(v),2) for k,v in away.items()})

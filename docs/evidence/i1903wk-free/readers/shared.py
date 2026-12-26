"""shared.py SET...: every `shelter shared` row at the ridge: what the tank stood in, what it took, the walks of tank and healer, the places of the five, the wind; then the party's seconds apart (> 20 yd from the healer) over the 12 s after it."""
import sys,math
from ev import *
from sec import at
for d in sys.argv[1:]:
    n=0;agg=C.defaultdict(list);k=C.Counter()
    for S in base.keys(d):
        if not any(r[3]==241869 and r[0]>=S['from']-1 for r in S['dealt']): continue
        lo,hi,end=fight(S);h=S['healer'];last=-99
        for x in S['ev']:
            if x[2]!='shelter' or x[3]!='shared' or not lo-8<=x[0]<=hi or x[0]-last<3: continue
            last=x[0];p=x[4];n+=1;q=lambda t:{str(S['members'][g][1]):(round(math.dist(at(S,g,t),at(S,h,t))) if at(S,g,t) and at(S,h,t) else None) for g in S['members'] if g!=h}
            tk=S['tank'];cr=[u for u,v in S['ctarget'].items() if any(abs(z[0]-x[0])<1.5 for z in v)]
            held=[S['members'][r[1]][1] for r in S['taken'] if r[4]==1241464 and abs(r[0]-x[0])<1.5]
            k[('stood in one' if (p.get('stands_in') or 0)>=0 and p.get('stands_in') is not None else 'stood in none',p.get('result'))]+=1
            ap=st.mean(any((v or 0)>20 for v in q(x[0]+s).values()) for s in range(0,12));agg['apart share of the next 12 s'].append(ap)
            print(d,S['label'],'%.1f (+%.0f)'%(x[0],x[0]-lo),{a:p.get(a) for a in('result','index','stands_in','tank_ms','healer_ms','draws','apart','phase','ms_until_wind')},'yd to the healer',q(x[0]),'5 s on',q(x[0]+5),'held',set(held),'creatures',len(cr))
    print('==',d,'shared rows',n,dict(k),{a:round(st.mean(v),2) for a,v in agg.items()})

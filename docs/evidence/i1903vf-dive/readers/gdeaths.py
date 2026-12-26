"""gdeaths.py FILE.sqlite...: every death of a member between the key's start and The Hoardmonger's first blow; health over the last 6 s, distances, killer, the gap of the server's rows before it."""
from dives import *
from lows import nm
for f in sys.argv[1:]:
    L=keys(f);n=0;stalls=0
    for K in L:
        ts=sorted({p[0] for g in K['members'] for p in K['pos'].get(g,()) if p[0]<=K['end']}|{x[0] for x in K['taken']+K['dealt'] if x[0]<=K['end']});gp=[(b,b-a) for a,b in zip(ts,ts[1:]) if b-a>=1];stalls+=len(gp)
        he=next(q for q in K['members'] if K['members'][q][2]=='healer');ta=next(q for q in K['members'] if K['members'][q][2]=='tank')
        for t,g in K['dead']:
            n+=1;d=lambda o:(lambda a,b:f"{((a[1]-b[1])**2+(a[2]-b[2])**2)**.5:.0f}" if a and b else '?')(near(K,g,t-1),near(K,o,t-1))
            s=C.Counter()
            for x in K['taken']:
                if x[1]==g and t-6<=x[0]<=t+.1: s[f"{nm(K,x[4])} of {x[3]}"]+=x[5]
            k=next((x for x in reversed(K['taken']) if x[1]==g and x[0]<=t+.1),None);e=next((e[4] for e in K['ev'] if e[2]=='death' and e[3]=='died' and e[1]==g and abs(e[0]-t)<.01),{})
            hp={int(t-p[0]):f"{p[3]/p[4]:.0%}" for p in K['pos'].get(g,()) if t-6<=p[0]<=t and p[4]};r=e.get('ready') or {}
            print(f"{K['label']} {K['route']} {t:.1f} s {K['members'][g][0]} {SP[K['members'][g][1]]} by {nm(K,k[4]) if k else '?'} of {k[3] if k else '?'} | health 6..0 s before {[hp[i] for i in sorted(hp,reverse=True)]} | healer {d(he)} yd tank {d(ta)} yd | "+', '.join(f'{a} {b//1000}k' for a,b in s.most_common(4))+f" | own ready {[nm(K,z[0]) for z in r.get('own',[]) if not z[1]]} externals ready {[nm(K,z[1]) for z in r.get('externals',[]) if not z[2]]} | Forbearance {any(a[1]==g and a[2]==25771 and t-30<=a[0]<=t for a in K.get('aura',()))}{' AFTER A STALL' if any(t-6<=b<=t+.3 for b,_ in gp) else ''}")
    print(pathlib.Path(f).stem,'parties',len(L),'deaths',n,'party gaps of 1 s and more',stalls,'| begins of The Hoardmonger',{r:round(sorted(K['end'] for K in L if K['route']==r and K['boss'])[len([1 for K in L if K['route']==r and K['boss']])//2]) for r in {K['route'] for K in L if K['boss']}})

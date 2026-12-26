"""When each creature of the first gather dies (seconds from the stand), its largest health, and the damage each member gave the Avatar of Determination until the pack is under 3, as a share of all its damage in that time."""
import base,sec,mark,json,sys,collections as C
for a in sys.argv[1:]:
    for S in ([base.log(a)] if a.isdigit() else [x for x in base.keys(a.split('.')[0]) if x['label'] in a.split('.')[1:]]):
        m=mark.marks(S);b=sec.series(S);o=S['from'];z=o+m['stand'];D=C.Counter()
        for r in S['dealt']: D[r[2]]+=r[5]
        print('==',S['label'],m)
        L=[(round(y-z),str(S['unit'][u][1])[:18],round(D[u]/1e6,1)) for u,(x,y) in b.items() if x<z+30 and D[u]>1e6 and 'Tomb' not in str(S['unit'][u][1])]
        print('  ',' '.join(f"{n}:{h}M@{t}" for t,n,h in sorted(L)))
        av=[u for u in b if S['unit'].get(u,(0,''))[1]=='Avatar of Determination']
        if not av: continue
        hp=[(x[0],x[3]/x[4]) for x in S['pos'].get(av[0],[]) if x[4]]
        print('   avatar health % by 10 s from stand',[next((round(100*h) for t,h in hp if t>=z+s),None) for s in range(0,120,10)])
        A=C.Counter();T=C.Counter()
        for r in S['dealt']:
            if z<=r[0]<=o+(m['under3'] or 80): T[r[1]]+=r[5];A[r[1]]+=r[5]*(r[2]==av[0])
        print('   share on it',{str(S['members'][g][1])[:12]:round(A[g]/max(1,T[g]),2) for g in T})

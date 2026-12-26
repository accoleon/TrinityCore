"""Of the blows of an area ability from the tank's stand to fewer than three alive: the share that hits each creature while it lives (tombs apart); and each creature's distance to the tank and to the melee."""
import base,sec,mark,json,sys,math,collections as C,statistics as st
AB={50842:'BloodBoil',433895:'Vampiric',81297:'Consecr',50622:'Bladest',446005:'Reap',845:'Cleave',315961:'Dreadn',77478:'Earthq',188443:'ChainL',319175:'BlackPowder',280720:'SecretT'}
L=json.load(open(base.W+'logs.json'))
G=[('blood logs',[base.log('22980036'),base.log('26968381')])]+[(d,[S for S in base.keys(d) if not any(t<=S['to'] for t,g in S['dead'])]) for d in sys.argv[1:] or('sg','sp')]
short=lambda n:str(n).split()[-1][:6]
for k,SS in G:
    H=C.defaultdict(C.Counter);N=C.defaultdict(C.Counter);R=C.Counter();T=0;dist=C.defaultdict(list)
    for S in SS:
        m=mark.marks(S);b=sec.series(S);o=S['from'];a,z=o+m['stand']+3,o+(m['under3'] or 85);T+=z-a
        cre={u:short(S['unit'][u][1]) for u in b if any(w in str(S['unit'][u][1]) for w in('Avatar','Mauler','Frostfang','Revenant','Squall','Rumbler'))}
        bl=C.defaultdict(list)
        for r in sorted(S['dealt'],key=lambda r:r[0]):
            if a<=r[0]<=z and r[4] in AB:
                q=bl[(r[1],r[4])]
                if q and r[0]-q[-1][0]<.35: q[-1][1].add(r[2])
                else: q.append((r[0],{r[2]}))
        for (g,sp),q in bl.items():
            for t,hit in q:
                R[AB[sp]]+=1
                for u,n in cre.items():
                    if b[u][0]<=t<=b[u][1]: N[AB[sp]][n]+=1;H[AB[sp]][n]+=u in hit
        for s in range(int(a),int(z)):
            for u,n in cre.items():
                if b[u][0]<=s<=b[u][1]:
                    p=sec.at(S,u,s)
                    for g in S['members']:
                        w=sec.at(S,g,s)
                        if p and w: dist[(n,str(S['members'][g][1])[-7:])].append(math.dist(p,w))
    print('==',k,round(T/len(SS)),'s a side')
    cs=sorted({n for c in N.values() for n in c})
    for ab in AB.values():
        if R[ab]: print(f"  {ab:12} {60*R[ab]/T:5.1f}/min",' '.join(f"{n}:{H[ab][n]/N[ab][n]:.2f}" for n in cs if N[ab][n]),f"all {sum(H[ab].values())/max(1,sum(N[ab].values())):.2f} creatures a blow {sum(H[ab].values())/R[ab]:.1f}")
    ms=sorted({m for _,m in dist})
    for n in cs: print('   yd to',n,' '.join(f"{m}:{st.median(dist[(n,m)]):.1f}/{st.quantiles(dist[(n,m)],n=10)[8]:.0f}" for m in ms if len(dist[(n,m)])>3))

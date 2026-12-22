"""patch.py RETAIL.json: Earthquake's landing 1247366 and patch 1247367 of Loa Speaker Nanea: hits, sizes before mitigation, the patch's first tick after the landing that hit the same player, players a landing hits"""
import json,sys,collections as C,statistics as st
R=json.load(open(sys.argv[1]))
for lo,hi in((2,17),(18,22),(23,25)):
    a=[];b=[];g=C.Counter();n=C.Counter();casts=0;runs=0;allg=C.Counter()
    for x in R['units']:
        r=R['runs'][x['run']]
        if not lo<=r['level']<=hi or not any(c[1]==1296722 for c in x['casts']): continue
        runs+=1; casts+=sum(1 for c in x['casts'] if c[1]==1296722 and c[2]=='cast'); L=[q for q in x['hits'] if q[1]==1247366]; P=[q for q in x['hits'] if q[1]==1247367]
        a+=[q[4] for q in L]; b+=[q[4] for q in P]
        E=[c[0] for c in x['casts'] if c[1]==1296722 and c[2]=='cast']
        for e in E: n[len({q[3] for q in L if -.3<q[0]-e<1.5})]+=1
        for p in P:
            l=[q[0] for q in L if q[3]==p[3] and 0<=p[0]-q[0]<3]; g[round(p[0]-l[-1],1) if l else 'no landing on him']+=1
            k=[p[0]-e for e in E if p[0]>=e]; allg[int(k[-1]) if k else None]+=1
    if a: print(f'+{lo}..{hi} runs {runs} casts {casts} landing hits {len(a)} raw {st.median(a)/1e3:.0f}k, patch ticks {len(b)} raw {st.median(b)/1e3 if b else 0:.0f}k; players hit a cast {sorted(n.items())}; first tick after the landing {g.most_common(8)}; seconds after the cast {sorted(allg.items(),key=str)[:14]}')

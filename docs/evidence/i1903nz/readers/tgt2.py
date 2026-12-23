import json,collections as C
R=json.load(open('retail.json')); O=json.load(open('ours.json'))
# target of every finished cast/hit: at the tank by time; for all spells of trash
N={241814,241813,241816,241869,241876,245139,245146,245148,245855,241872,245145,241911,245752}
for X,n in((R,'retail'),(O,'ours')):
    b=C.Counter();un=C.defaultdict(C.Counter)
    for x in X['units']:
        if x['entry'] not in N or not (x['casts'] or x['hits']): continue
        T=X['runs'][x['run']]['tank']; t0=min([c[0] for c in x['casts']]+[h[0] for h in x['hits']])
        if n=='retail':
            for c in x['casts']:
                if c[2]=='cast' and c[3] not in(None,-1): b[x['entry'],'cast',c[1],'<5' if c[0]-t0<5 else '>5',c[3]==T]+=1
        last=-9
        seen={}
        for h in sorted(x['hits'],key=lambda h:h[0]):
            if h[1]==1: continue
            if h[0]-seen.get(h[1],-9)>(12 if h[1] in(1238439,) else 5): b[x['entry'],'hit',h[1],'<5' if h[0]-t0<5 else '>5',h[3]==T]+=1
            seen[h[1]]=h[0]
    print(n)
    for k in sorted({k[:4] for k in b}): print('  ',k,'tank',b[k+(True,)],'other',b[k+(False,)])

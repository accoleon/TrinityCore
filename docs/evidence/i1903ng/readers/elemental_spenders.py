import json,sys,collections as C
for f in sys.argv[1:]:
    k=json.load(open(f))['kills'][0]; ev=k['events']
    srcs={e['source'] for e in ev if 'Elemental' in str(e.get('source',''))}
    for s in sorted(srcs):
        cast=[(e['t_s'],e['ability']) for e in ev if e.get('source')==s and e['type']=='cast']
        # enemy count: damage events of Flame Shock+EQ+CL: per 1 s volley count of most hits of one ability
        vol=C.defaultdict(C.Counter)
        for e in ev:
            if e.get('source')==s and e['type']=='damage': vol[int(e['t_s'])][e['ability']]+=1
        def n(t):
            b=0
            for d in (-2,-1,0,1,2):
                for a,c in vol[int(t)+d].items():
                    if a in(77478,298765): b=max(b,c/2)   # quake ticks
                    if a in(188389,): b=max(b,c/1)
                    if a in(188443,): b=max(b,min(c,5))
            return b
        r=C.defaultdict(lambda:[0,0])
        for t,a in cast:
            if a in(117014,462620,61882):
                k_=round(n(t)); k_=min(k_,8); r[k_][a!=117014]+=1
        tot=C.Counter(a for t,a in cast)
        print(f.split('/')[-1],s,dict(tot),{k:f'{v[0]}/{v[1]}' for k,v in sorted(r.items())})

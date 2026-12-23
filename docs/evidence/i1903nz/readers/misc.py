import json,collections as C,statistics as st
R=json.load(open('retail.json')); O=json.load(open('ours.json')); M=json.load(open('more.json'))
q=lambda v,p:sorted(v)[int(round(p*(len(v)-1)))] if v else None
print({k for x in R['units'][:400] for k in [tuple(c[2:4]) for c in x['casts'][:1]]})
for X,n in((R,'retail'),(O,'ours')):
    for s in (1241214,1246687,1246847):
        b=C.Counter();early=C.Counter()
        for x in X['units']:
            T=X['runs'][x['run']]['tank']; ev=[c for c in x['casts'] if c[1]==s]
            if not ev: continue
            t0=min([c[0] for c in x['casts']]+[h[0] for h in x['hits']])
            for c in ev: 
                r='tank' if c[3]==T else 'none' if c[3] in(None,-1) else 'other'
                b[c[2],r]+=1
                early[c[2],'<10s' if c[0]-t0<10 else '>10s',r]+=1
        h=C.Counter()
        for x in X['units']:
            T=X['runs'][x['run']]['tank']
            t0=min([c[0] for c in x['casts']]+[h2[0] for h2 in x['hits']]+[1e9])
            for a in x['hits']:
                if a[1]==s: h['<10' if a[0]-t0<10 else '>10', a[3]==T]+=1
        print(n,s,dict(b),dict(early),'hits',dict(h))
# totems
for X,n in((R,'retail'),(O,'ours')):
    per=[];first=[];life=[];cnt=C.Counter();by=C.defaultdict(lambda:[0,0,0.,0])
    cal=C.defaultdict(list)
    for x in X['units']:
        if x['entry']==248666:
            hs=sorted(h[0] for h in x['hits']); by[x['run']][0]+=len(hs); by[x['run']][1]+=1
            t=[c[0] for c in x['casts']]
            if hs: 
                life.append(hs[-1]-hs[0]); per+= [b-a for a,b in zip(hs,hs[1:])]
                if t: first.append(hs[0]-t[0])
            cnt['with hits' if hs else 'none']+=1; cnt['casts',tuple(sorted({c[1] for c in x['casts']}))]+=1
        if x['entry']==245143:
            tt=sorted([h[0] for h in x['hits']]); by[x['run']][3]+=sum(c[1]==1246820 for c in x['casts'])
            if tt: by[x['run']][2]+=tt[-1]-tt[0]
    print(n,'totem: life of hits',[q(life,p) for p in(.1,.5,.9)],'gap',[q(per,p) for p in(.1,.5,.9)],'first after cast',[q(first,p) for p in(.1,.5,.9)],cnt)
    print([ (X['runs'][r]['level'],v[0],v[1],round(v[2]),v[3]) for r,v in by.items()])

import json,collections as C
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nz/work/'
O=json.load(open(W+'ours.json'));R=json.load(open(W+'retail.json'))
for n,D in(('ret',R),('ours',O)):
    for x in D['units']:
        if x['entry']==250478 and (x['level'] in(20,24)):
            h=[k for k in x['hits'] if k[1]==1309964]
            if not h: continue
            t0=h[0][0]; T=D['runs'][x['run']]['tank']
            print(n,x['level'],x['run'],'n',len(h),'t0',round(t0),'span',round(h[-1][0]-t0,1),'taken',x['taken'],'ticks at',sorted(C.Counter(round(k[0]-t0) for k in h).items())[:14],[ (round(c[0]-t0,1),c[1],c[2]) for c in x['casts'][:6]])

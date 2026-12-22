import json,sys,math,cmath,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ja/tree/docs/evidence/i1903ja/readers'); import casts_lib as L
W='/home/accoleon/wowmidnight-runtime/evidence/i1903ja/work/'
D=json.load(open(W+'retail.json')); G=C.defaultdict(list); S=C.defaultdict(list); wb=C.defaultdict(list)
for x in D['units']:
    if x['entry'] not in L.NAME: continue
    beg={c[1] for c in x['casts'] if c[2]=='begin'}
    ev=sorted((c[0],c[1]) for c in x['casts'] if c[1] in L.SP and (c[2]=='begin' or c[1] not in beg))
    for a,b in zip(ev,ev[1:]):
        if b[0]-a[0]<60: G[x['entry']].append(b[0]-a[0])
    by=C.defaultdict(list)
    for t,s in ev: by[s].append(t)
    for s,t in by.items():
        for a,b in zip(t,t[1:]): S[x['entry'],s].append(b-a)
    if x['entry']==245146:
        sw=sorted(h[0] for h in x['hits'] if h[1]==1)
        for c in x['casts']:
            if c[2]=='begin':
                dur=3 if c[1]==1246957 else 2
                wb[L.SP[c[1]]].append(sum(c[0]<t<c[0]+dur for t in sw)/dur)
for e,v in G.items():
    if len(v)>30:
        b=max((abs(sum(cmath.exp(2j*math.pi*z/p) for z in v))/len(v),p) for p in [i/1000 for i in range(1000,1500,1)]); print(L.NAME[e],len(v),'period',b[1],'concentration',round(b[0],2))
for k,v in sorted(S.items()):
    if len(v)>30: print(L.NAME[k[0]],L.SP[k[1]],L.show(v),' '.join(f'{a}:{b}' for a,b in sorted(C.Counter(round(z/1.215) for z in v).items()) if b>len(v)*.02))
print({k:(round(sum(v)/len(v),3),len(v)) for k,v in wb.items()})

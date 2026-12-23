import json,collections as C,sys
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nz/tree/docs/evidence/i1903ja/readers'); import casts_lib as L
R=json.load(open('retail.json'));O=json.load(open('ours.json'));M=json.load(open('more.json'))
dk={i for i,r in enumerate(R['runs']) if M[r['code']]['players'].get(str(r['tank']),[0,''])[1]=='DeathKnight'}
for n,D,f in(('dk',R,lambda x:x['run'] in dk and x['level']>=10),('ours',O,lambda x:1)):
    a=C.Counter();rows=[];ty=C.Counter()
    for x in D['units']:
        if not f(x) or x['entry'] not in(241808,241813,241816,241874,241876,241809,241872): continue
        T=D['runs'][x['run']]['tank']; h=sorted((k for k in x['hits'] if k[1]==1),key=lambda k:k[0])
        for k in h: ty[k[12] if n=='ours' else (k[7],bool(k[4]))]+=1
        for p,q in zip(h,h[1:]):
            d=q[0]-p[0]
            if d>25: continue
            a['all']+=1
            if 3.95<=d<=4.05: a['4.0']+=1; rows.append((x['run'],round(p[0],1),x['entry'],x['key'],p[3],q[3],p[12:] and p[12],q[12:] and q[12]))
            if d>7.5: a['8+']+=1
    print(n,a,{k:round(v/sum(ty.values()),3) for k,v in ty.most_common()})
    rows.sort(); print(len(rows)); 
    if n=='ours': print(C.Counter((r[0],round(r[1])) for r in rows).most_common(12)); print(*rows[:25],sep='\n')

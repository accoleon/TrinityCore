import json,collections as C,sys
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nz/tree/docs/evidence/i1903ja/readers'); import casts_lib as L
R=json.load(open('retail.json'));O=json.load(open('ours.json'));M=json.load(open('more.json'))
dk={i for i,r in enumerate(R['runs']) if M[r['code']]['players'].get(str(r['tank']),[0,''])[1]=='DeathKnight'}
print(len(dk),'DK runs')
def col(D,f,lo,hi):
    gap=C.defaultdict(C.Counter);n=C.Counter();s=C.Counter();land=C.Counter()
    for x in D['units']:
        if not f(x) or x['entry'] not in L.NAME or not lo<=x['level']<=hi: continue
        for a,b in L.life(x):
            if b-a<=6: continue
            h=sorted(k[0] for k in x['hits'] if k[1]==1 and a<=k[0]<=b); n[x['entry']]+=len(h); s[x['entry']]+=b-a
            for p,q in zip(h,h[1:]): gap[x['entry']][min(8,round((q-p)*5)/5)]+=1
    return gap,n,s
A=col(R,lambda x:x['run'] in dk,10,25);B=col(O,lambda x:1,0,99);Z=col(R,lambda x:x['run'] not in dk,10,25)
for e in L.NAME:
    if A[2][e] and B[2][e] and A[1][e]>50:
        print(L.NAME[e],'swings/s DK %.3f other %.3f ours %.3f'%(A[1][e]/A[2][e],Z[1][e]/Z[2][e],B[1][e]/B[2][e]))
        for n,X in(('dk',A),('ours',B)):
            t=sum(X[0][e].values()); print('   ',n,{k:round(100*v/t) for k,v in sorted(X[0][e].items()) if v/t>.02})
# pet targets
c=C.Counter()
for x in R['units']:
    r=R['runs'][x['run']]
    for k in x['casts']:
        if k[1] in(1241214,1246687,1297778,1238440,1239860,1297699) and k[2]=='cast': c[k[1],str(k[3]) in M[r['code']]['players']]+=1
print(c)
# first cast distributions
for e,s in((241869,1241463),(241869,1240280),(245139,1297778),(245146,1246957),(245146,1246986),(241911,1296518),(241816,1238440),(241872,1309919)):
    v=[]
    for x in R['units']:
        if x['entry']!=e or not R['runs'][x['run']]['hits']: continue
        d=[h[0] for h in x['hits']]+([x['taken'][0]] if x['taken'][0] else [])
        t=[k[0] for k in x['casts'] if k[1]==s]
        if d and t: v.append(round(min(t)-min(d)))
    print(e,s,sorted(C.Counter(v).items()))

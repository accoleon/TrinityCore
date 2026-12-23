import json,collections as C,sys
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nz/tree/docs/evidence/i1903ja/readers'); import casts_lib as L
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nz/work/'
O=json.load(open(W+'ours.json'));R=json.load(open(W+'retail.json'))
for n,D in(('ret',R),('ours',O)):
    c=C.Counter();st=0;casts=0;alive=0
    for x in D['units']:
        if x['entry']!=241816 or x['level']<18: continue
        S=L.life(x); alive+=sum(b-a for a,b in S)
        h=sorted(k[0] for k in x['hits'] if k[1]==1238439 and k[2]); run=[]
        for t in h:
            if run and t-run[-1]>3: c[len(run)]+=1; run=[]
            run.append(t)
        if run: c[len(run)]+=1
    print(n,'alive',round(alive),'casts',sum(c.values()),'per min',round(60*sum(c.values())/alive,2),sorted(c.items()))
# units per run and seconds alive each
for n,D in(('ret',R),('ours',O)):
    u=C.defaultdict(lambda:C.defaultdict(list))
    for x in D['units']:
        if x['level'] in(18,19,20,21,22,23,24,25) and x['entry'] in L.NAME and L.life(x): u[x['entry']][x['run']].append(sum(b-a for a,b in L.life(x)))
    nr=len({r for e in u for r in u[e]})
    print(n,nr); print({L.NAME[e]:(round(sum(len(v) for v in u[e].values())/nr,1),round(sum(map(sum,u[e].values()))/max(1,sum(len(v) for v in u[e].values())),1)) for e in L.NAME if e in u})
print([ (O['runs'][r]['level'],O['runs'][r]['instance']) for r in range(8)])

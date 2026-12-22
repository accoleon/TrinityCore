import pickle,collections,statistics as st
exec(open('/tmp/fs/spells.py').read().split("rows=coll")[0])
R=collections.defaultdict(list); C=collections.Counter()
for o in O:
    if o['set']=='ref' and o['label']!='+24' or o['set'] not in('ref','dn','dj'): continue
    k=key(o); H=sorted(o['heals'])
    cr=[(h[0],h[3]+h[4],h[2]) for h in H if h[5] and not h[6] and h[2] in(77472,8004,61295,73685)]
    for h in H:
        if h[2] in(77472,61295,73685) and not h[6] and h[5]: C[k,'crits']+=1
        if h[2]==382311:
            C[k,'aa']+=1
            v=[c for c in cr if 0<=h[0]-c[0]<=1.2]
            if v: R[k,len(v)==1,v[-1][2]].append((h[3]+h[4])/v[-1][1])
print(C)
for k,v in R.items(): v.sort(); print(k,len(v),[round(v[int(len(v)*q)],3) for q in(.1,.25,.5,.75,.9)])

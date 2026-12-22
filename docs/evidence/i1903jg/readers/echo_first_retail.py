import json,collections as C
R=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ja/work/retail.json'))
G=C.Counter();V=C.Counter();n=0
for i,r in enumerate(R['runs']):
    U=[x for x in R['units'] if x['run']==i and x['entry']==245146]
    L=[]
    for x in U:
        e=[c[0] for c in x['casts'] if c[1]==1246957 and c[2]=='cast']; v=[c[0] for c in x['casts'] if c[1]==1246986 and c[2]=='begin'] or [c[0] for c in x['casts'] if c[1]==1246986]
        if e: L.append((e[0],x['key'],x['taken'][0],e,v))
    L.sort()
    if i in (0,5,12,20,22,24,30): print(r['level'],[(k,t,e[:4],v[:3]) for _,k,t,e,v in L])
    for a in range(len(L)):
        for b in range(a+1,len(L)):
            if any(abs(p-q)<16 for p in L[a][3] for q in L[b][3]):
                m=min((abs(p-q),q-p) for p in L[a][3] for q in L[b][3]); G[round(m[1],1)]+=1; n+=1
    for _,k,t,e,v in L:
        if v: V[round(v[0]-e[0],1)]+=1
print('pairs fighting together',n,'smallest gap',sorted(G.items())); print('first volley after first echo',sorted(V.items()))

import base,json,collections as C
A,B=C.defaultdict(lambda:[0,0,0]),C.defaultdict(lambda:[0,0,0])
L=[base.log(r) for r in json.load(open('logs.json'))];O=[S for d in('ul','uj','uq') for S in base.keys(d)]
for X,D in((L,A),(O,B)):
    for S in X:
        av=[r[0] for r in S['dealt'] if r[3]==241869];lo,hi=min(av)-8,max(av)+10
        for r in S['taken']:
            if lo<=r[0]<=hi: d=D[(r[3],r[4])];d[0]+=1;d[1]+=r[5]+(r[6] or 0);d[2]+=r[7] or 0
names={};[names.update(S['names']) for S in L]
print('entry spell | logs hits/fight  M/fight unmit/hit k | ours')
for k in sorted(set(A)|set(B),key=lambda k:-A[k][1]/len(L)-B[k][1]/len(O))[:34]:
    f=lambda D,n:f"{D[k][0]/n:6.1f} {D[k][1]/n/1e6:6.2f} {D[k][2]/max(1,D[k][0])/1e3:6.0f}"
    print(k,names.get(k[1],names.get(str(k[1]),''))if isinstance(names,dict) else '','|',f(A,len(L)),'|',f(B,len(O)))

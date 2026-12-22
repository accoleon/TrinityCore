"""mk.py: the gathers as the replay reads them"""
import pickle,collections,bisect
O=pickle.load(open('/tmp/fs/both.pkl','rb'))[3:]; G=[]; i=-1
for k in('dn','dj','df','dd','dg'):
    F=pickle.load(open(f'/tmp/fi/g_{k}.pkl','rb')); H=pickle.load(open(f'/tmp/fs/h_{k}.pkl','rb'))
    for f,o in zip(F,H):
        if not o: continue
        i+=1; b=O[i]
        if sorted(b['role'].values())!=['d','d','d','h','t']: continue
        mx={m:max([x[8] for x in f['taken'] if x[1]==m] or [1.1e6]) for m in b['role']}; h=b['h']
        loss={m:[(x[0],x[4]) for x in f['taken'] if x[1]==m and x[4]>0 and x[0]>=0] for m in b['role']}
        oth={m:[(x[0],x[4]+.25*x[5],x[1]!=x[2]) for x in f['heals'] if x[2]==m and x[1]!=h and x[3]!=98021 and x[0]>=0] for m in b['role']}
        # Nature's Guardian heals the healer from its own list
        d=[s for s,fe,ty,q in o['ev'] if fe=='rotation' and ty=='dispel_cast']
        # hits on three and more members at once
        A=sorted((t,m,a/mx[m]*100) for m in loss for t,a in loss[m]); ph=[]; j=0
        while j<len(A):
            e=j; 
            while e<len(A) and A[e][0]-A[j][0]<.6: e+=1
            q=collections.Counter()
            for t,m,a in A[j:e]: q[m]+=a
            v=sorted(q.values(),reverse=True)
            if len(v)>=3 and v[2]>=12: ph.append((A[j][0],v[2])); j=e
            else: j+=1
        fd=min([t for t,m in b['dead']] or [None],key=lambda x:x if x is not None else 1e9)
        G.append(dict(set=k,n=b['n'],alive=b['alive'],mx=b['mx'],role=b['role'],h=h,max=mx,loss=loss,other=oth,dispels=d,phit=ph,draw=f['o']['draw_s'],walk=0,first=fd,firstrole=next((b['role'][m] for t,m in b['dead'] if t==fd),None),dead=b['dead'],outcome=b['outcome'],eff=b['heals'],spirit=any(a[2]==245855 for a in f['life'].values())))
pickle.dump(G,open('/tmp/fs/G.pkl','wb')); print(len(G),collections.Counter(min(g['mx'],7) for g in G))

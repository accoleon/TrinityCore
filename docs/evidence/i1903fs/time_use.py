import pickle,collections,statistics as st
exec(open('/tmp/fs/casts.py').read().split("tab=coll")[0])
K=['ref +24','ref +25','ref +22','ours']
OFF={378081,108271,57994,79206,2825,1295132,1267089,188389,1291894,1239490,377081,1295147}
gap=collections.defaultdict(list); ct=collections.defaultdict(list); D=collections.defaultdict(collections.Counter); T=collections.Counter(); per=collections.defaultdict(list)
after=collections.defaultdict(list)
for o in O:
    if o['mx']<7: continue
    k=key(o); l=loss5(o); hd=[t for t,m in o['dead'] if m==o['h']]; hd=hd[0] if hd else 1e9
    C=[c for c in o['casts'] if c[2] not in OFF]
    # merge duplicates
    for a,b in zip(C,C[1:]):
        g=b[0]-a[0]; ln=a[1]-a[0]
        if .5<g<4: gap[k,'inst' if ln<.3 else 'cast'].append(g if ln<.3 else b[0]-a[1])
    for a in C:
        if a[1]-a[0]>.3: ct[k,a[2]].append(a[1]-a[0])
    iv=[(a,max(z,a+1.25)) for a,z,_ in C]
    ok=[s<len(o['alive']) and o['alive'][s]>=7 and s<hd and l[s]>=3e5 for s in range(len(l))]
    P=o['pos']; import bisect
    pt=[p[0] for p in P]
    def at(t):
        i=bisect.bisect_left(pt,t)
        if i==0 or i>=len(P): return None
        a,b=P[i-1],P[i]
        if b[0]-a[0]>4: return None
        f=(t-a[0])/max(.001,b[0]-a[0]); return a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f
    for s in range(len(l)):
        if not ok[s]: continue
        T[k]+=1
        for j in range(10):
            t=s+j/10+.05; bz=any(a<=t<z for a,z in iv if abs(a-t)<4)
            p,q=at(t-.3),at(t+.3); mv=None if not p or not q else ((p[0]-q[0])**2+(p[1]-q[1])**2)**.5/.6>2
            if bz: D[k]['busy',]+=1
            else:
                cx=any(t<c[0]<t+2.2 and c[4]>0 and c[0]-c[4]<=t for c in o['canc'])
                hz=any(m for m in ())
                D[k]['idle','cancelled cast' if cx else 'moving' if mv else 'still' if mv is False else '?']+=1
for k in K:
    n=sum(D[k].values()); print(k,T[k],'s',{str(a):round(v/n,3) for a,v in D[k].most_common()})
    for w in('inst','cast'):
        v=sorted(gap[k,w]); q=[round(v[int(len(v)*x)],2) for x in(.05,.1,.25,.5,.75,.9)] if v else None; print('   start to start after an instant' if w=='inst' else '   landing to next start',len(v),q)
    for s in(1064,77472,188443): 
        v=sorted(ct[k,s]); print('   cast time',N[s],len(v),[round(v[int(len(v)*x)],2) for x in(.1,.25,.5,.75,.9)] if v else None)

#!/usr/bin/env python3
"""stored.py PICKLE: the logged rogues' stored combo points 196911 and Ancient Arts 1269163 as each finisher goes out, stacks spent by it, and the seconds Secret Technique had
been ready (its recharge from its own casts: the shortest interval seen)."""
import sys, pickle, collections as C, bisect, statistics as S
D = pickle.load(open(sys.argv[1],'rb')); spec='Rogue-Subtlety'; F={280719:'technique',441776:'coup',196819:'eviscerate',319175:'powder',426591:'bite',185313:'dance',121471:'blades'}
R=C.defaultdict(list); iv=[]
for r,X in D['ref'].items():
    if spec not in X: continue
    p=X[spec]; st=[]; aa=[]; n=0
    for t,w,s,k in sorted(p['a'],key=lambda x:x[0]):
        if s==196911: n={'applybuff':1,'applybuffstack':k,'removebuffstack':k,'removebuff':0}.get(w,n); st.append((t,n))
        if s==1269163: aa.append((t,w in('applybuff','refreshbuff')))
    ts=[x[0] for x in st]; ta=[x[0] for x in aa]
    f=lambda t:(lambda i: st[i][1] if i>=0 else 0)(bisect.bisect_right(ts,t)-1); g=lambda t:(lambda i: aa[i][1] if i>=0 else False)(bisect.bisect_right(ta,t)-1)
    last={}; pt=None
    for t,s in sorted(p['c']):
        if s not in F or t-last.get(s,-9)<.4: continue
        last[s]=t; R[F[s]].append((f(t-.03),g(t-.03),f(t-.03)-f(t+.25)))
        if s==280719:
            if pt: iv.append(t-pt)
            pt=t
for k,v in R.items(): print(k,len(v),'stored before',round(S.mean(x[0] for x in v),1),sorted(C.Counter(x[0] for x in v).items()),'ready',f"{S.mean(x[1] for x in v)*100:.0f}%",'spent',round(S.mean(x[2] for x in v),1))
print('intervals of Secret Technique', [round(x,1) for x in sorted(iv)[:15]], [round(x,1) for x in S.quantiles(iv,n=10)])
iv=[]
for k,X in D['ours'].items():
    if k[0]==3 and spec in X:
        c=sorted(t for t,s in X[spec]['c'] if s==280719); c=[t for i,t in enumerate(c) if not i or t-c[i-1]>1]; iv+=[b-a for a,b in zip(c,c[1:])]
print('ours', [round(x,1) for x in S.quantiles(iv,n=10)])

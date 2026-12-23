# Earthquake: coverage of the alive pack by seconds since the last cast, and what the cast's first tick covered
from lib import *
for g0 in('logs','ours'):
    A=C.defaultdict(list);F=[];cat=C.Counter()
    for g,r,X in srcs():
        s='Shaman-Elemental'
        if g!=g0 or s not in X: continue
        H=C.defaultdict(list);E={}
        for p in X.values():
            for x in p['d']: H[x[4]].append(x[0]);E[x[4]]=x[5]
        for v in H.values(): v.sort()
        cs=sorted(t for t,k in X[s]['c'] if k==462620)
        cc=[]
        for t in cs:
            if not cc or t-cc[-1]>.7: cc.append(t)
        b=[]
        for x in X[s]['d']:
            if x[1]==77478:
                if b and x[0]-b[-1][0]<.06: b[-1][1].add(x[4])
                else: b.append([x[0],{x[4]}])
        for t,hit in b:
            if any(E[c] in BOSS for c in hit): continue
            al=set(hit)
            for c,v in H.items():
                if v[0]<=t<=v[-1]:
                    i=bisect.bisect_left(v,t+.0001)
                    if t-v[i-1]<4 and i<len(v) and v[i]-t<4: al.add(c)
            if len(al)<10: continue
            i=bisect.bisect_right(cc,t)-1
            if i<0: continue
            k=min(7,int(t-cc[i])); 
            # only when no other cast overlaps
            if i and cc[i-0]-cc[i-1]<6.2: k=(k,'overlap')
            else: k=(k,'alone')
            A[k].append((len(hit)/len(al),len(al)))
    print(g0)
    for k in sorted(A,key=lambda z:(z[1],z[0])):
        v=[a for a,_ in A[k]]; print('  ',k,len(v),'mean %.2f'%S.mean(v),'under half %.0f%%'%(100*sum(a<.5 for a in v)/len(v)),'over .9 %.0f%%'%(100*sum(a>=.9 for a in v)/len(v)))

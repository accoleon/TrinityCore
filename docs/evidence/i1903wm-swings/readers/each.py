"""each.py JSON...: per side the interval between a creature's swings, how long after it came within 7 yd of the member it strikes first its first swing falls, and swings at damage dealers: per gather in the first 5 s from the second five creatures are on the tank, how many in 100 ms at one member, share of its health, deaths from above 90 % in one instant."""
import sys,json,collections,statistics as st,bisect
from bunch import load,spans,q
G=collections.defaultdict(list)
for K in load(sys.argv[1:]): G['logs' if K['side']=='log' else 'ours'].append(K)
for side,Ks in G.items():
    iv=[];ar=[];g5=[];multi=collections.Counter();n=0;lone=[];big=[];full=[];secs=0;perg=[];allm=collections.Counter()
    for K in Ks:
        sw,sec,tk=spans(K); S=[s for s,_ in sec]; secs+=len(S)
        begins=[s for i,s in enumerate(S) if not i or s-S[i-1]>8]
        by=collections.defaultdict(list)
        for h in K['hits']:
            if h[3]==1: by[h[2]].append(h)
        for un,v in by.items():
            for a,b in zip(v,v[1:]):
                if .3<b[0]-a[0]<8: iv.append(b[0]-a[0])
        # arrival
        P=K['pos']; C=K['cpos'] if side=='ours' else {k:v for k,v in P.items()}
        for un,v in by.items():
            c=C.get(un) or C.get(un.replace('.0','.1')); m=P.get(str(v[0][4])) or P.get(f"{v[0][4]}.0"); t=v[0][0]
            if not c or not m: continue
            mt=[x[0] for x in m]; last=None; far=False; arr=None
            for x in c:
                if x[0]>t+.05: break
                i=bisect.bisect_left(mt,x[0]); i=min(max(i,0),len(m)-1)
                if abs(m[i][0]-x[0])>1.5: continue
                d=((m[i][1]-x[1])**2+(m[i][2]-x[2])**2)**.5
                sc=100 if side=='log' and False else 1
                d/=sc
                if d>12: far=True; arr=None
                elif d<=7 and far and arr is None: arr=x[0]
            if arr is not None: ar.append(t-arr)
        # damage dealers
        dd={int(p) for p,(s,r) in K['players'].items() if r=='dps'}; mx={}
        for h in K['hits']:
            if h[8]: mx[h[4]]=h[8]
        ev=collections.defaultdict(list)
        for h in K['hits']:
            if h[4] in dd and h[3]==1: ev[h[4]].append(h)
        for s in begins:
            perg.append(sum(1 for w in ev.values() for h in w if s<=h[0]<=s+5))
        for w,v in ev.items():
            i=0
            while i<len(v):
                j=i
                while j+1<len(v) and v[j+1][0]-v[i][0]<=.1: j+=1
                k=len({h[2] for h in v[i:j+1]}); allm[k]+=1
                sh=sum(h[5] for h in v[i:j+1])/(mx.get(w) or 1); big.append(sh)
                if k>=2: lone.append((K['key'],v[i][0],K['players'][str(w)][0],k,round(sh,2)))
                i=j+1
        n+=len(begins)
    print(side,'keys',len(Ks)); print(f"  interval of one creature: n {len(iv)} median {st.median(iv):.2f} mean {st.mean(iv):.2f} p10 {q(iv,.1):.2f} p90 {q(iv,.9):.2f}")
    H=collections.Counter(round(x*4)/4 for x in iv); print('   ',{k:round(100*v/len(iv)) for k,v in sorted(H.items()) if v>.01*len(iv)})
    print(f"  arrival within 7 yd to first swing: n {len(ar)} median {st.median(ar) if ar else 0:.2f} p25 {q(ar,.25):.2f} p75 {q(ar,.75):.2f}")
    print(f"  gathers {n}: swings at damage dealers in the first 5 s {sum(perg)} = {sum(perg)/n:.2f} a gather, gathers with one {sum(x>0 for x in perg)}")
    print(f"  at damage dealers, creatures striking one member within 100 ms, a key: { {k:round(v/len(Ks),2) for k,v in sorted(allm.items())} }; share of health p50 {q(big,.5):.2f} p90 {q(big,.9):.2f} max {max(big):.2f}")
    for x in sorted(lone,key=lambda x:-x[4])[:16]: print('    ',x)

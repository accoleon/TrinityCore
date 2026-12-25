from split import *
import statistics as st, bisect
ref=refside("24460440",hi=900); new=pickle.load(open("/tmp/ng/new.pk","rb"))
m=next(a for a,s in ref['members'].items() if s=="Warlock-Demonology")
sp=[(x[0],x[4]) for x in ref['casts'] if x[1]==m and x[4]]
T=[a for a,b in sp]
def SP(t):
    i=bisect.bisect(T,t); c=[sp[j] for j in (i-1,i) if 0<=j<len(sp)]
    c=min(c,key=lambda v:abs(v[0]-t)); return c[1] if abs(c[0]-t)<2.5 else None
D=defaultdict(list)
for h in ref['hits']:
    if h[1]!=m or h[6]: continue
    s=SP(h[0])
    if s: D[nm(h[2],ref['names'])].append((h[0],h[3]/s,h[5]))
for k,v in sorted(D.items(),key=lambda x:-len(x[1])):
    if len(v)<8: continue
    r=sorted(x[1] for x in v); q=lambda p:r[int(p*(len(r)-1))]
    # per 0.1 s group sizes
    g=Counter(round(h[0],2) for h in ref['hits'] if h[1]==m and nm(h[2],ref['names'])==k)
    print(f"{k:24} n={len(v):5} nc/SP p5 {q(.05):7.3f} p25 {q(.25):7.3f} med {q(.5):7.3f} p75 {q(.75):7.3f} p95 {q(.95):7.3f}   hits/instant {sum(g.values())/len(g):.1f}")

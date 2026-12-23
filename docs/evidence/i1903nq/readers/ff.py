"""ff.py PICKLE: noncritical Coup strike 1 and clone hits per attack-power free measure: against the last noncritical Eviscerate 196819 of the same target within 6 s; Flawless Form stacks from the logged aura."""
import sys, pickle, collections as C, bisect, statistics as S
D = pickle.load(open(sys.argv[1],'rb')); spec='Rogue-Subtlety'
R=C.defaultdict(list); E=C.defaultdict(list)
for r,X in D['ref'].items():
    if spec not in X: continue
    p=X[spec]; st=[]; n=0
    for t,w,s,k in sorted(p['a'],key=lambda x:x[0]):
        if s!=441326: continue
        n={'applybuff':1,'applybuffstack':k,'removebuffstack':k,'removebuff':0}.get(w,n); st.append((t,n))
    ts=[x[0] for x in st]; f=lambda t: st[bisect.bisect_right(ts,t)-1][1] if st and t>=ts[0] else 0
    for x in p['d']:
        if x[3] or x[6] or not x[9]: continue
        if x[1] in (462241,462242,462243,1269205,196819): R[(x[1])].append((f(x[0]-.01),x[9],x[0],x[4]))
    co=sorted(x for x in p['d'] if x[1]==462241)
    for x in co: E['before'].append(f(x[0]-.6)); E['at'].append(f(x[0]+.02)); E['+0.58'].append(f(x[0]+.58))
print({k:(S.mean(v),S.median(v)) for k,v in E.items()})
for s,v in R.items():
    b=C.defaultdict(list)
    for n,a,_,_ in v: b[min(n,14)].append(a/1e3)
    print(s,{k:(round(S.median(x)),len(x)) for k,x in sorted(b.items())})

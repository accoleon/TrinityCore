# damage per second of every spec on the boss alone and on the stacked first gather: log, before (i1903nd) and after
from split import *
import statistics as st
NEW,NB,NS=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
def rate(o,m,a,n,boss): return sum(h[3] for h in o['hits'] if h[1]==m and a<=h[0]<a+n and (not boss or h[4]==BOSS))/n/1e3
old=pickle.load(open("/tmp/ng/ours.pk","rb")); new=pickle.load(open(NEW,"rb"))
print(f"boss {NB} s, stack {NS} s; k damage per second, median (each copy); ratio to the log")
for run in ("24953478","23351536","24460440"):
    ref=refside(run); specs=set(ref['members'].values()); L=[o for o in old if set(o['members'].values())==specs]; N=[o for o in new if set(o['members'].values())==specs]
    for boss in (1,0):
        n=NB if boss else NS; f=(lambda s:boss0(s['hits'])) if boss else (lambda s:stack0(s['hits']))
        def ok(o):
            a=f(o); return a is not None and (not boss or bossend(o['hits'])-a>=n-5)
        def new_ok(o): return ok(o) and ((o['label'] in 'aj ak al am an ao ap aq ar'.split())==bool(boss))
        l=[o for o in L if ok(o)]; w=[o for o in N if new_ok(o)]
        print(f"\n{run} {'boss' if boss else 'stack'}  starts: log {f(ref):.0f}, before {[(o['label'],round(f(o))) for o in l]}, after {[(o['label'],round(f(o))) for o in w]}")
        for m,s in ref['members'].items():
            r=rate(ref,m,f(ref),n,boss)
            g=lambda K:[rate(o,next(x for x,q in o['members'].items() if q==s),f(o),n,boss) for o in K]
            B,A=g(l),g(w); mb,ma=(st.median(B) if B else 0),(st.median(A) if A else 0)
            print(f"  {s:22} log {r:6.0f} | before {mb:6.0f} ({mb/r:.2f}) | after {ma:6.0f} ({ma/r:.2f}) worst {min(A,default=0)/r:.2f} {[round(x) for x in A]} | after/before {ma/mb if mb else 0:.2f}")

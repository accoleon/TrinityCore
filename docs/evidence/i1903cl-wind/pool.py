"""pool.py CUT_S BEFORE=ARCHIVE... : AFTER=ARCHIVE...: snow.py's values of several sets pooled on each side; the chance of the difference of means from 200000 random relabellings of the keys."""
import sys,io,contextlib,random,statistics as st,os
cut=sys.argv[1]; i=sys.argv.index(":"); A,B=sys.argv[2:i],sys.argv[i+1:]
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),"snow.py")).read().split("cut=int(sys.argv[1])")[0]; exec(src)
def side(x): return [d for a in x for d in load(a.split("=")[1],int(cut))]
a,b=side(A),side(B); random.seed(1); print(f"to {cut} s:",A and [x.split('=')[0] for x in A],len(a),"keys;",[x.split('=')[0] for x in B],len(b),"keys")
for k in("n20","n50","max","first_n","first80","first","dmg150","tanklow60","ndeaths","tankdeaths","wipes","wind","windtank","f300","f420"):
    x=[d[k] for d in a]; y=[d[k] for d in b]
    if None in x+y: continue
    al=x+y; s=sum(al); o=abs(st.mean(x)-st.mean(y)); h=0
    for _ in range(200000):
        p=sum(random.sample(al,len(x))); h+=abs(p/len(x)-(s-p)/len(y))>=o-1e-9
    print(f"{k:10s} mean {st.mean(x):8.2f} -> {st.mean(y):8.2f}  median {st.median(x):7.1f} -> {st.median(y):7.1f}  range {min(x)}..{max(x)} -> {min(y)}..{max(y)}  chance {h/200000:.3f}")

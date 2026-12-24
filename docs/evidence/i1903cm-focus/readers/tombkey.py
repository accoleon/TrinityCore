# mean stood seconds of the damage dealers' tombs per key: permutation over keys
import re,subprocess,sys,itertools,statistics as st
src=open("pertomb.py").read().replace("out[best[1]].append(((e-t)/1000,","out[(mem[next(iter(mem))][0][-2:],best[1])].append(((e-t)/1000,").split("for ro,X in out.items()")[0]
def run(f):
    sys.argv=["x",f]; g={}; exec(src,g); return g["out"]
F=sys.argv[1:3]; a=run(F[0]); b=run(F[1])
for ro in("dps","tank","healer"):
    for name,ix in(("stood s",0),("dealer s",2)):
        A=[st.mean(x[ix] for x in v) for k,v in sorted(a.items()) if k[1]==ro]; B=[st.mean(x[ix] for x in v) for k,v in sorted(b.items()) if k[1]==ro]
        d=abs(st.mean(A)-st.mean(B)); z=A+B; h=t=0
        for c in itertools.combinations(range(len(z)),len(A)):
            s=sum(z[i] for i in c); t+=1; h+=abs(s/len(A)-(sum(z)-s)/len(B))>=d-1e-9
        print(ro,name,[round(x,1) for x in A],round(st.mean(A),1),[round(x,1) for x in B],round(st.mean(B),1),"chance",round(h/t,3))

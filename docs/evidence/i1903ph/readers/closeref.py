"""closeref.py RUN...: `close.py` for the stored retail runs, from the creatures' position samples (the nearest within 3 s; 5 or more sampled)."""
import sys,os,math,bisect,json,collections as C
KS=sys.argv[1:]; E="/home/accoleon/wowmidnight-runtime/evidence/i1903-tempo/readers/extract.py"
src=open(E).read().split("\ndef ours(")[0]; __file__=E; sys.argv=["x"]; exec(src); from pathlib import Path
m=mod(); G=open(os.path.dirname(E)+"/tables.py").read().rsplit("main()",1)[0]; sys.argv=["x",os.path.dirname(E)+"/../work/j","/dev/null",*KS]; exec(G); S=[]
def lin(v,t):
    i=bisect.bisect_left(v,[t])
    if i<=0 or i>=len(v): return v[max(0,min(i,len(v)-1))][1:3]
    a,b=v[i-1],v[i]; f=(t-a[0])/max(1e-6,b[0]-a[0]); return a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f
for K in KS:
    r=m.resolve_ref(K,m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))); off=-(r.record["clock"]["fight_start_minus_run_start_s"]); pos=r.positions(); d=load(K); tk=d["pos"][d["tank"]]
    for us in gathers(d):
        a,b=us[0]["start"],us[-1]["start"]
        if len(us)<8 or any(x[0]<=a<=(x[1] or 0) for x in d["boss"].values()): continue
        t0=next((s for s in range(int(b)-3,int(b)+15) if all(math.dist(lin(tk,s+i),lin(tk,s+i+1))<2 for i in(0,1))),None)
        if t0 is None: continue
        res=None; sh=[]
        P={u["key"]:[[x[0]-off,x[2],-x[1]] for x in pos.get(u["key"],[])] for u in us}
        for s in range(t0,t0+21):
            D=[]
            for u in us:
                if (u["death"] or 9e9)<s or not P[u["key"]]: continue
                v=P[u["key"]]; i=bisect.bisect_left(v,[s]); c=min((v[j] for j in(i-1,i) if 0<=j<len(v)),key=lambda p:abs(p[0]-s))
                if abs(c[0]-s)<=3: D.append(math.dist(c[1:3],lin(tk,s)))
            if len(D)<5: sh.append(-1); continue
            f=sum(x<=8 for x in D)/len(D); sh.append(f)
            if f>=.8: res=s-t0; break
        S.append(res if res is not None else 21); print(K,f"stop {t0} ({b-t0:+.0f}), {len(us)}: after {res} s; "+" ".join(f"{x:.1f}" for x in sh))
S.sort(); print("ref",len(S),"stands, median",S[len(S)//2],"s, not in 20 s",sum(x>20 for x in S))

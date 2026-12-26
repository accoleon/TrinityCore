"""Cryo Surge as applications (hits on one member under 2.6 s apart): hits each, what they removed, and the healer's place at the long ones."""
import base,json,collections as C,math,statistics as st,sys
def apps(S):
    o=S['from'];out=[]
    for g in S['members']:
        run=[]
        for r in sorted((r for r in S['taken'] if r[4]==1239871 and r[1]==g),key=lambda r:r[0])+[None]:
            if r and run and r[0]-run[-1][0]<2.6: run.append(r);continue
            if run: out.append((g,run))
            run=[r] if r else []
    return out
def at(S,g,t):
    q=[x for x in S['pos'].get(g,[]) if abs(x[0]-t)<4];return min(q,key=lambda x:abs(x[0]-t))[1:3] if q else None
def main():
    sides=[('log',base.log(r)) for r in json.load(open('/home/accoleon/wowmidnight-runtime/i1903te-work/logs.json'))]
    for d in sys.argv[1:]: sides+=[(d,S) for S in base.keys(d)]
    A=C.defaultdict(list)
    for k,S in sides:
        for g,run in apps(S):
            a,b,t=at(S,g,run[0][0]),at(S,S['healer'],run[0][0]),at(S,S['tank'],run[0][0])
            A[k].append((len(run),run[-1][0]-run[0][0],sum(r[5] for r in run)/1e6,math.dist(a,b) if a and b else None,math.dist(b,t) if b and t else None,S['label'],round(run[0][0]-S['from']),S['members'][g][1]))
    for k,v in A.items():
        n=C.Counter(min(x[0],8) for x in v)
        print(k,'applications',len(v),'sides',len({x[5] for x in v}),'hits each',' '.join(f"{i}:{100*n[i]//len(v)}%" for i in sorted(n)),'removed M: median',round(st.median(x[2] for x in v),2),'over 0.8M:',sum(x[2]>.8 for x in v))
        for x in sorted(v,key=lambda x:-x[2])[:9 if k!='log' else 6]: print('   ',x[5],f"at {x[6]} {x[7]} hits {x[0]} in {x[1]:.1f}s {x[2]:.2f}M, healer {x[3] and round(x[3])} yd, tank-healer {x[4] and round(x[4])} yd")
if __name__=='__main__': main()

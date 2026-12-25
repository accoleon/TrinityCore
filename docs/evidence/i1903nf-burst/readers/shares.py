_s=open('/tmp/nf/split.py').read(); exec(_s[:_s.rindex('if __name__')])
from math import log
def lm(a,b): return a if abs(a-b)<1e-9 else (a-b)/log(a/b)
if __name__=="__main__":
    db_="/tmp/nf/"+(A[0] if A else "nd.sqlite"); 
    keys=PAIR
    for r,ks in keys.items():
        L=meas(ref_tl(r),*W); O=[meas(ours_tl(db_,k),*W) for k in ks]; n=len(O)
        gap=L["dps"]-sum(o["dps"] for o in O)/n; out=[f"{r} log {L['dps']/1e3:.0f} ours {(L['dps']-gap)/1e3:.0f} gap {gap/1e3:.0f}"]
        for g in GR:
            parts=[0,0,0]
            for o in O:
                a,b=L[g],o[g]
                if min(a[0],a[1],a[2],b[0],b[1],b[2])<=0: parts[0]+=(a[3]-b[3])/n; continue
                w=lm(a[3],b[3]) if b[3]>0 else 0
                for i in range(3): parts[i]+=w*log(a[i]/b[i])/n
            out.append(f"  {g:7s} "+" ".join(f"{x} {100*p/gap:+4.0f}%" for x,p in zip(("casts","hits/cast","per hit"),parts))+f"  total {100*sum(parts)/gap:+4.0f}%")
        for k in list(PASS.values())+["other"]: out.append(f"  {k:9s} {100*(L[k]-sum(o[k] for o in O)/n)/gap:+4.0f}%")
        print("\n".join(out))

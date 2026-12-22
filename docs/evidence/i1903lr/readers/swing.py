from lib import *
for n in N:
    r=run(n)
    u=[k for k in r["units"] if k[0]==244889][0]; u0=r["units"][u][1]
    H=[(h[0]-u0,h[8],h[4]) for h in r["hits"] if h[1]==u and h[2]==1]
    seq=[(b[0]-u0,"B"+str(b[2])[-3:]) for b in r["begins"] if b[1]==u]+[(c[0]-u0,"C") for c in r["casts"] if c[1]==u and c[2]!=1]+[(k[0]-u0,"K") for k in r["kicks"] if k[1]==u]+[(t,"swing%s"%h) for t,h,_ in H]
    print(n,len(H)," ".join(f"{t:.1f}{w}" for t,w in sorted(seq))[:1500])

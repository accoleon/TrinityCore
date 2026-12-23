"""da.py RUN...: the tank's yards a second at 0-10 s after each Death's Advance (all casts out of a boss fight) and the histogram of its speed over the draws of 8 or more."""
import sys
KS=sys.argv[1:]; src=open("tanksec.py").read().split("tot=C.")[0]; sys.argv=["x",*KS]; exec(src)
for K in KS:
    d=load(K); tk=d["pos"][d["tank"]]; H=C.Counter(); A=[[] for _ in range(12)]
    vel=lambda s:(lambda p,q:math.hypot(p[0]-q[0],p[1]-q[1]))(lin(tk,s),lin(tk,s+1))
    G=[(us[0]["start"],us[-1]["start"]) for us in gathers(d) if len(us)>=8]
    for a,b in G:
        for s in range(int(a),int(b)): H[min(14,int(vel(s)))]+=1
    da=[t for t,m,x in d["casts"] if m==d["tank"] and x==48265]
    for t in da:
        if any(a-5<=t<=b for a,b in G):
            for i in range(12): A[i].append(vel(t+i))
    print(K,"DA casts",len(da),"in draws",len(A[0]),"in draws median yd/s by s after:"," ".join(f"{sorted(x)[len(x)//2]:.1f}" for x in A if x)," hist"," ".join(f"{k}:{H[k]}" for k in sorted(H)))

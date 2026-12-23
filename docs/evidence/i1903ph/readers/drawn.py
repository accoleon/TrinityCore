"""drawn.py KEY...: from each `draw` of a leg's creature to the next leg's order (or the stand): seconds, the tank's yards in them, the seconds under 2 and 6 yd/s."""
import sys
KS=sys.argv[1:]; src=open("tanksec.py").read().split("tot=C.")[0]; sys.argv=["x",*KS]; exec(src)
A=[]
for K in KS:
    d=load(K); tk=d["pos"][d["tank"]]; ev=[e for e in pickle.load(open(W+K+".pkl","rb"))["ev"] if e[1]==d["tank"] and e[2]=="pull.chain"]
    for i,e in enumerate(ev):
        if e[5]["result"]!="draw": continue
        n=next((x for x in ev[i+1:] if x[5]["result"] in("target","stand","regroup","collapse_begin","jail_wait","gathered","timeout","end")),None)
        if not n: continue
        a,b=e[0],n[0]; k=max(1,round((b-a)*4)); v=[math.hypot(*(p-q for p,q in zip(lin(tk,a+(b-a)*j/k),lin(tk,a+(b-a)*(j+1)/k))))/((b-a)/k+1e-9) for j in range(k)]
        A.append((b-a,sum(x<2 for x in v)*(b-a)/k,sum(x<6 for x in v)*(b-a)/k)); print(K,f"{a:.1f} {e[5]['name']} at {e[5]['distance']:.0f} yd -> {n[5]['result']} {b-a:.2f} s, under 2 yd/s {A[-1][1]:.1f}, under 6 {A[-1][2]:.1f}")
print(len(A),"draws",len(KS),"keys; seconds a key",[round(sum(x[i] for x in A)/len(KS),1) for i in range(3)])

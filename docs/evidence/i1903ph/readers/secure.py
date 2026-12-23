"""secure.py KEY...: every `pull.secure` window of the gathers: seconds, the loose creatures, the tank's walk and casts in it, whether the first loose creature came back and what the tank had pressed in the 1.5 s before."""
import sys
KS=sys.argv[1:]; src=open("tanksec.py").read().split("tot=C.")[0]; sys.argv=["x",*KS]; exec(src)
S=C.Counter()
for K in KS:
    d=load(K); tk=d["pos"][d["tank"]]; ev=[e for e in pickle.load(open(W+K+".pkl","rb"))["ev"] if e[1]==d["tank"]]; o=None
    for e in ev:
        if e[2]!="pull.secure": continue
        if e[5]["result"]=="begin": o=e
        elif o:
            a,b=o[0],e[0]; p,q=lin(tk,a),lin(tk,b); cs=[d["abil"].get(str(x),str(x)) for t,m,x in d["casts"] if m==d["tank"] and a-.3<=t<=b+.2]
            before=[str(x) for t,m,x in d["casts"] if m==d["tank"] and a-8<=t<a]
            print(K,f"{a:.1f} {b-a:4.1f} s {e[5]['result']:5} loose {o[5]['unheld']}->{e[5]['unheld']} {o[5]['name']} on {o[5]['victim']} lead {o[5]['lead']:.2f} moved {math.hypot(p[0]-q[0],p[1]-q[1]):.0f} yd casts {','.join(cs)}"); S[e[5]['result']]+=1; S['sec '+e[5]['result']]+=b-a; o=None
print(dict(S),"over",len(KS),"keys")

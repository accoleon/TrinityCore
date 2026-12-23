"""loose.py KEY...: over the draws of 8 or more, the share of drawn creatures that fight the party but not the tank (`pull.stand_pack` rows: fighting, on_tank)."""
import sys
KS=sys.argv[1:]; src=open("tanksec.py").read().split("tot=C.")[0]; sys.argv=["x",*KS]; exec(src)
f=o=0
for K in KS:
    d=load(K); G=[(u[0]["start"],u[-1]["start"]) for u in gathers(d) if len(u)>=8 and not any(x[0]<=u[0]["start"]<=(x[1] or 0) for x in d["boss"].values())]; a=b=0
    for e in pickle.load(open(W+K+".pkl","rb"))["ev"]:
        if e[2]=="pull.stand_pack" and any(x<=e[0]<=y for x,y in G): a+=e[5]["fighting"]; b+=e[5]["on_tank"]
    f+=a; o+=b; print(K,"creature-rows",a,"not on the tank",f"{1-b/a:.1%}")
print("all",f"{1-o/f:.1%}")

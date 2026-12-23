"""orders.py KEY...: the seconds of `melee.py` under a controller's order or an escort: the order, its creature, where that creature stands from the tank and whether it moves, and for an escort whether Death Grip was ready (25 s) with the creature within 30 yd of the tank."""
import sys,re,io,contextlib
A=sys.argv[1:]; sys.argv=["x","-v",*A]; buf=io.StringIO()
with contextlib.redirect_stdout(buf): exec(open("melee.py").read())
L=[l for l in buf.getvalue().splitlines() if re.match(r"[a-d][a-d] \d+ ",l)]; EV={K:pickle.load(open(W+K+".pkl","rb"))["ev"] for K in A}; O=C.Counter()
for l in L:
    K,s,m=l.split()[:3]; s=int(s)
    if "controller" not in l.split("|")[0] and "Escort" not in l.split("|")[0]: continue
    a=[e for e in EV[K] if e[1]==m and e[2]=="target.assist" and e[5]["what"]=="attack" and e[0]<=s+1]; a=a[-1][5] if a else {}
    q=next((e[5] for e in EV[K] if e[2]=="pull.stand_pack" and s-1<=e[0]<s+1),None); u=[x.split(":") for x in q["units"].split(";") if x and x.split(":")[0]==str(a.get("entry"))]
    ds=sorted((round(math.hypot(float(x[1])-q["tank_x"],float(x[2])-q["tank_y"])),x[4] if len(x)>4 else "") for x in u)
    g=[e[0] for e in EV[K] if e[1]=="Blood" and e[2] in("cooldown.cast","rotation.cast") and str(e[5].get("spell"))=="49576" and e[0]<=s]; ready=not g or s-g[-1]>25
    k=re.sub(r" \d+$","",str(a.get("reason"))); O[(k if "Escort" not in l.split("|")[0] else "escort",a.get("target"),"grip ready" if ready and ds and any(8<x[0]<=30 for x in ds) else "")]+=1
    print(K,s,m,l.split("hp units")[1].split("|")[0][3:70],"->",a.get("target"),k,ds[:5],"grip ready" if ready else "")
for k,v in O.most_common(): print(v/len(A),k)

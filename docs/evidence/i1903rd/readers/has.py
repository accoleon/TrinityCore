import sys,pickle,re
d,k,a,b,pat=sys.argv[1:6]; N=int(sys.argv[6]) if len(sys.argv)>6 else 330
P=pickle.load(open(f"/tmp/i1903rd/s_{d}_{k}.pkl","rb"));last=None
for e in P["ev"]:
    if float(a)<=e[0]<=float(b):
        s=" ".join(f"{q}={round(v,2) if isinstance(v,float) else v}" for q,v in e[4].items() if q not in("instance_id","party","group") and v not in("",None))
        s=f"{P['mem'].get(e[1],'-')[:4]} {e[2]}.{e[3]} "+s
        if re.search(pat,s) : print(f"{e[0]:.1f} {s}"[:N])

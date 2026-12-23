"""stops.py: every chained gather: seconds from its begin to the first contact, how it ended its draw, legs drawn of the plan, creatures dropped."""
import pickle,collections as C
S=C.Counter(); print("key  begin  first contact after  draw ended by (legs drawn/planned) at s  seconds from the first contact  dropped creatures")
for K in "aa ab ac ad ba bb bc bd".split():
    ev=pickle.load(open(f"work/{K}.pkl","rb"))["ev"]; c=None
    for t,m,f,x,y,p in ev:
        if m!="Blood": continue
        if f=="pull.chain":
            r=p["result"]
            if r=="begin": c=dict(t=t,first=None,stop=None,legs=0,living=p["living"],pack=p["pack"])
            if not c: continue
            if r=="stop": c["stop"]=(p["why"],p["leg"],p["legs"],t)
            if r=="stand": c["stand"]=t; c["kind"]=p["kind"]
            if r in("gathered","timeout","tank_health") and "dropped" in p:
                n=c["first"]; S[K]+=1; S["all"]+=1
                w=c["stop"][0] if c["stop"] else "all drawn"; S[w]+=1; S[w+" dropped"]+=p["dropped"]
                if c["living"]>=8: S["8+ "+w]+=1
                if w=="timeout": print(K,f"{c['t']:.0f} +{(n or t)-c['t']:.0f} {w} {c['stop'][1]}/{c['stop'][2]} at {c['stop'][3]-c['t']:.0f} s, {c['stop'][3]-(n or t):.0f} s after contact; living {c['living']}, dropped {p['dropped']}, stand {c.get('kind')}")
                c=None
        elif f=="pull.stand_pack" and c and c["first"] is None and p["fighting"]>0 and p["chain"]: c["first"]=t
print(dict(S))

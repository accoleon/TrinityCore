from echo import *
c=collections.Counter();mn=[];cast=collections.Counter()
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    for a,b in fur:
        for k,E in echoes.items():
            if not E.get("cast") or not(E["t"]+2500<a<=E["end"]): continue
            for p in P:
                m=99
                for t in range(a,min(b,a+4000),200):   # before the first activations
                    q=at(p,t,700)
                    if q: m=min(m,math.dist(q,E["pos"]))
                if m<3: c["<3 first 4 s of Fury"]+=1
                m=99
                for t in range(a+4000,b,200):
                    q=at(p,t,700)
                    if q: m=min(m,math.dist(q,E["pos"]))
                if m<3: c["<3 later in Fury"]+=1
print(c)

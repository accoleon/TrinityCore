import sys,bisect,collections as C; sys.path.insert(0,'qg'); import lib
S=lib.load('qz.pkl'); G=lib.groups(S)
Q=[("SS",197835,1269340,.6),("BP",319175,1269565,1.3),("Evis",196819,1269205,1.3),("BS",53,1269209,.6),("SSt",185438,1269336,.6),("ST",280720,1269560,1.3)]
for n,a,cl,w in Q:
    for g,ss in G.items():
        T=C.defaultdict(lambda:[0,0])
        for x in ss:
            h=sorted(d[0] for d in x.s["d"] if d[1]=="Subtlety" and d[2]==a); k=sorted(d[0] for d in x.s["d"] if d[1]=="Subtlety" and d[2]==cl)
            cl_=[]
            for t in h:
                if cl_ and t-cl_[-1][0]<.5: cl_[-1][1]+=1
                else: cl_.append([t,1])
            for t,c in cl_:
                z=bisect.bisect_left(k,t); b=(1 if c==1 else 2 if c==2 else 3 if c<=4 else 5 if c<=6 else 7)
                T[b][1]+=1; T[b][0]+= z<len(k) and k[z]<=t+w
        print(n,g,"n a key",sum(v[1] for v in T.values())//len(ss),{b:f"{v[1]//len(ss)}: {v[0]/v[1]:.2f}" for b,v in sorted(T.items())})

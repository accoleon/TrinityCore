import pickle,collections as C
P=pickle.load(open('pk/no/bc.pkl','rb')); print({k:(v if not isinstance(v,(list,dict)) else type(v)) for k,v in P.items()},P['mem'],P['enc'])
c=C.Counter((e[2],e[3]) for e in P['ev'])
for x,n in sorted(c.items()):
    e=next(e for e in P['ev'] if (e[2],e[3])==x); print(n,x,str(e[4])[:260])

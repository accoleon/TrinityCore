import pickle,sys,json
d,k,a,b,who=sys.argv[1:6]; a=float(a);b=float(b)
P=pickle.load(open(f"s_{d}_{k}.pkl","rb")); m=P['mem']; H=[g for g,n in m.items() if n.startswith(who)][0]
skip={('heal','projection'),('rotation','cast_verified')}
for t,g,f,y,p,x,z in P['ev']:
    if not a<=t<=b: continue
    s=json.dumps(p)
    if g==H and f in('pull','way','follow','owner','steer','order','controller','posture','spacing','carry','gate','avoid','stuck','formation','move','combat','target') or (g!=H and f in('pull','way') and m[H].split()[0] in s):
        print(round(t,2),m.get(g,'-')[:4],(round(x),round(z)) if x else '',f+'.'+y,' '.join(f"{q}={v if not isinstance(v,float) else round(v,1)}" for q,v in p.items() if v not in('',None,0,0.0,False))[:420])

import sys,pickle,json
P=pickle.load(open(sys.argv[1],'rb'));a,b=float(sys.argv[2]),float(sys.argv[3]);keys=sys.argv[4].split(',')
for s,g,f,y,d,x,z in P['ev']:
    if a<=s<=b:
        j=json.dumps(d)
        if any(k in j for k in keys): print(f"{s:7.2f} {P['mem'].get(g,'-')[:6]:6} {f}.{y} ({x and round(x)},{z and round(z)}) {j[:420]}")

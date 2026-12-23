import sys,pickle,json
P=pickle.load(open(sys.argv[1],'rb'));a,b=float(sys.argv[2]),float(sys.argv[3]);types=set(sys.argv[4].split(','));cut=int(sys.argv[5]) if len(sys.argv)>5 else 600
drop={'group','instance_id'}
for s,g,f,y,d,x,z in P['ev']:
    if a<=s<=b and (f+'.'+y in types or f in types or y in types):
        print(f"{s:7.2f} {P['mem'].get(g,'-')[:6]:6} {f}.{y} "+(' '.join(f"{k}={round(v,1) if isinstance(v,float) else v}" for k,v in d.items() if k not in drop))[:cut])

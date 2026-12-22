"""win.py PKL SIDE SPEC FROM TO [feature filter,...]: every server row of one member in a window"""
import sys,pickle,json
S=pickle.load(open(sys.argv[1],'rb')); s=S[sys.argv[2]]; g=[k for k,v in s['who'].items() if v==sys.argv[3]][0]; a,b=map(float,sys.argv[4:6]); F=sys.argv[6].split(',') if len(sys.argv)>6 else None
R=[(u,k,'%.1f,%.1f '%(x or 0,y or 0)+json.dumps(d)) for u,q,k,d,x,y in s['X'] if q==g and a<=u<=b]+[(t,'CAST',str(sp)) for t,p,sp,tg,d in s['C'] if p==g and a<=t<=b]
for u,k,d in sorted(R,key=lambda r:r[0]):
    if F and not any(k.startswith(f) for f in F) and k!='CAST': continue
    print('%6.2f %s %s'%(u,k,d[:int(sys.argv[7]) if len(sys.argv)>7 else 420]))

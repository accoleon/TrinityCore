"""silent.py FILE.sqlite LABEL FROM TO [FEATURE.TYPE,...]: what the healer's rows say in a stretch, runs of equal rows folded; auras that end or begin."""
from dives import *
K=next(K for K in keys(sys.argv[1]) if K['label'].endswith(sys.argv[2]));a,b=float(sys.argv[3]),float(sys.argv[4]);want=sys.argv[5].split(',') if len(sys.argv)>5 else None
h=next(g for g in K['members'] if K['members'][g][2]=='healer');last=None
for g,m in K['members'].items(): print(m[0],SP[m[1]],[(int(t),f'{x:.0%}') for t,x in {int(p[0]):p[3]/p[4] for p in K['pos'][g] if a<=p[0]<=b and p[4]}.items()])
for t,g,f,ty,d in K['ev']:
    if g!=h or not a<=t<=b or(want and f'{f}.{ty}' not in want): continue
    s=json.dumps({k:v for k,v in d.items() if v not in(None,'',0,False,[],{})})[:200]
    if (f,ty)!=last: print(f'{t:.1f} {f}.{ty} {s}')
    last=(f,ty)
print('auras',[(round(x[0],1),x[2],x[3]) for x in K['aura'] if x[1]==h and a<=x[0]<=b and x[3]==0][:0])

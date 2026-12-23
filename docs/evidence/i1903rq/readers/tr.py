import sys,bisect,math,pickle
sys.path.insert(0,'.'); import lib
k,a,b,st=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
x=lib.load('rg.pkl')[k]
def at(p,t):
    j=bisect.bisect_left(p,(t,)); c=[q for q in p[max(0,j-1):j+1] if abs(q[0]-t)<=6]
    if not c: return None
    if len(c)==2 and c[1][0]>c[0][0]:
        f=(t-c[0][0])/(c[1][0]-c[0][0]); return (c[0][1]+f*(c[1][1]-c[0][1]),c[0][2]+f*(c[1][2]-c[0][2]))
    q=min(c,key=lambda q:abs(q[0]-t)); return q[1:3]
nm=x.s.get('names',{})
P={s:sorted(x.s['pos'][s]) for s in lib.SPECS}
t=a
print(k,'t alive | '+' | '.join(lib.SPECS))
while t<b:
    o=[]
    for s in lib.SPECS:
        q=at(P[s],t); c=[str(nm.get(z,z)) for u,z in x.s['c'][s] if t<=u<t+st] if s in sys.argv[5:] else []
        d=sum(x.dmg[s][i] for i in range(int(t),int(t+st)))/1e6
        o.append((f"({q[0]:.0f},{q[1]:.0f})" if q else '-')+f" {d:.0f}"+(' '+','.join(c) if c else ''))
    print(f"{t:5.0f} {len(x.alive[int(t)]):2d} | "+' | '.join(o)); t+=st

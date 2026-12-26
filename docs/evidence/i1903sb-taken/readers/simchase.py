import math
def al(way,yd):
    for a,b in zip(way,way[1:]):
        l=math.dist(a,b)
        if yd<l: return (a[0]+(b[0]-a[0])*yd/l,a[1]+(b[1]-a[1])*yd/l)
        yd-=l
    return way[-1]
def chase(f,sp,way,ws,dt=.5):
    r=[f]
    for k in range(1,60):
        g=al(way,ws*dt*k); a=r[-1]; d=math.dist(a,g)
        if d<=3: break
        s=min(1,sp*dt/d); r.append((a[0]+(g[0]-a[0])*s,a[1]+(g[1]-a[1])*s))
    return r
E1=(4299.31,-5045.44)
for name,f,t in(('k1',(4297,-5005),(4325,-5021)),('k6',(4289.4,-5003.2),(4325,-5011))):
    for goal in((4316,-5063),(4318,-5061)):
        for sp,ws in((7,7),(6.2,8.05),(7,8.05)):
            r=chase(f,sp,[t,(4322,-5046),goal],ws); d=[math.dist(p,E1) for p in r]
            print(name,goal,sp,ws,'nearest',round(min(d),1),'end',tuple(round(v) for v in r[-1]),{R:round(sum(x<=R for x in d)*.5,1) for R in(14,16,18,20)})

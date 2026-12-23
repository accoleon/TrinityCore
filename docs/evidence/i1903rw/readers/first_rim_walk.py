from math import *
D=[(4990,-4851.6),(5000.1,-4853.6),(4982.3,-4860.3),(4984.6,-4845.0),(5011.5,-4846),(5000.2,-4820.5),(4974.1,-4863.6),(4986.4,-4836.2),(4991.5,-4860.4)]
R=4.42; to=(4982.24,-4851.72); S=pi/6
def cr(a,b,d):
    s=(b[0]-a[0],b[1]-a[1]); l=s[0]**2+s[1]**2
    t=max(0,min(1,((d[0]-a[0])*s[0]+(d[1]-a[1])*s[1])/l)) if l else 0
    return hypot(a[0]+t*s[0]-d[0],a[1]+t*s[1]-d[1])<R,t
def step(p,kept):
    ds=[d for d in D if dist(p,d)>=R]; ins=[d for d in D if dist(p,d)<R]
    f=min(((cr(p,to,d)[1],d) for d in ds if cr(p,to,d)[0]),default=None)
    if not f: return to,kept
    f=f[1]; k=kept[1] if kept and kept[0]==f else 0
    ring=R/cos(S/2)+1; fa=atan2(p[1]-f[1],p[0]-f[0]); best=None
    for sg in (k or 1,-(k or 1)):
        if k and sg!=k and best: break
        a=fa+sg*.17; st=(ceil if sg>0 else floor)(a/S)*S; found=False
        for rad,n in((ring,6),(ring+R,3)):
            for i in range(n):
                q=(f[0]+cos(st+sg*i*S)*rad,f[1]+sin(st+sg*i*S)*rad)
                if dist(q,p)<1 or any(dist(q,d)<R or cr(p,q,d)[0] for d in ds) or any(dist(q,d)<R for d in ins): continue
                c=dist(q,p)+dist(q,to)
                if not best or c<best[0]: best=(c,q,sg)
                found=True; break
            if found: break
    if not best: return None,kept
    return best[1],(f,best[2])
p=(4997,-4843.5); kept=None; w=0
for i in range(20):
    q,kept=step(p,kept)
    if not q: print('none',p); break
    l=dist(p,q); g=min(l,2.8); p=(p[0]+(q[0]-p[0])/l*g,p[1]+(q[1]-p[1])/l*g) if l else p; w+=g
    print(f"{i*.4:.1f}s dest ({q[0]:.1f},{q[1]:.1f}) at ({p[0]:.1f},{p[1]:.1f}) left {dist(p,to):.1f}")
print(w)

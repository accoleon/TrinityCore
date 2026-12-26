import math
N=[(4166.99,-5071.39,5.261),(4162.13,-5090.81,0),(4161.43,-5116.5,0),(4167.58,-5133.18,0),(4194.32,-5151.53,5.274),(4167.58,-5133.18,0),(4161.43,-5116.5,0),(4162.13,-5090.81,0)]
def patrol(T,leave=98.7,v=2.5):
    t=(T-leave)%1e9; 
    # loop
    L=0; seg=[]
    for i in range(8):
        a=N[i];b=N[(i+1)%8]; d=math.dist(a[:2],b[:2]); seg.append((a,b,d/v,b[2]))
    tot=sum(s[2]+s[3] for s in seg); t=(T-leave)%tot
    for a,b,dt,p in seg:
        if t<dt: f=t/dt; return a[0]+f*(b[0]-a[0]),a[1]+f*(b[1]-a[1])
        t-=dt
        if t<p: return b[:2]
        t-=p
    return N[0][:2]
W=[(4316,-5090),(4216,-5141),(4163,-5155),(4146,-5140),(4138,-5112),(4128,-5122)]
def along(yd):
    for a,b in zip(W,W[1:]):
        d=math.dist(a,b)
        if yd<d: f=max(0,yd)/d; return a[0]+f*(b[0]-a[0]),a[1]+f*(b[1]-a[1])
        yd-=d
    return W[-1]
LEN=sum(math.dist(a,b) for a,b in zip(W,W[1:]))
def least(start,pace,tail):
    best=(99,0)
    for k in range(0,240):
        s=k/2; p=patrol(start+s)
        if s*pace-tail>LEN: break
        for b in range(0,5):
            y=s*pace-tail*b/4
            if y<0: continue
            q=along(min(y,LEN)); best=min(best,(round(math.dist(p,q),1),round(start+s)))
    return best
if __name__=='__main__':
    print('loop len',LEN,[ (T,tuple(round(c) for c in patrol(T))) for T in (117,120,124,128,135,142,155,162)])
    for st in range(75,175,5):
        print(st,[(p,t,least(st,p,t)) for p,t in ((8,25),(7,25),(6,25),(7,45),(5,45))], 'stand',round(min(math.dist(patrol(st+x),W[-1]) for x in range(25,100)),1))

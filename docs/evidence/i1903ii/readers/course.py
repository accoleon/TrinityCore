"""course.py: the chance that the off-route patrol 11000565 joins a gather of chain 21, by the course rule (the party's walk from pack to pack and its stand against the patrol's walk), over the patrol's places that agree with
the recorded `stand_patrol` second, against whether it joined."""
import math,sys
W=2.5
NODES=[(4161.43,-5116.5,0),(4167.58,-5133.18,0),(4194.32,-5151.53,5.274),(4167.58,-5133.18,0),(4161.43,-5116.5,0),(4162.13,-5090.81,0),(4166.99,-5071.39,5.261),(4162.13,-5090.81,0)]
def loop():
    p=[];t=0
    for i,(x,y,d) in enumerate(NODES):
        p.append((t,x,y)); 
        if d: t+=d; p.append((t,x,y))
        nx=NODES[(i+1)%len(NODES)]; t+=math.dist((x,y),nx[:2])/W
    p.append((t,NODES[0][0],NODES[0][1])); return p,t
L,T=loop()
def at(s):
    s%=T
    for a,b in zip(L,L[1:]):
        if s<=b[0]: f=(s-a[0])/(b[0]-a[0]) if b[0]>a[0] else 0; return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
    return L[-1][1:]
def along(way,yd):
    yd=max(0,yd)
    for a,b in zip(way,way[1:]):
        d=math.dist(a,b)
        if yd<=d: f=yd/d if d else 0; return a[0]+f*(b[0]-a[0]),a[1]+f*(b[1]-a[1])
        yd-=d
    return way[-1]
def meets(way,stand,phase,pace,tail,reach,standreach,until):
    """first second at which the patrol is within reach of a point the party walks through, or of the stand"""
    full=sum(math.dist(a,b) for a,b in zip(way,way[1:]))
    s=0
    while s<=until:
        p=at(phase+s); head=pace*s
        for k in range(5):
            q=head-tail*k/4
            if 0<=q<=full and math.dist(p,along(way,q))<=reach: return s
        if head>=full and math.dist(p,stand)<=standreach: return s
        s+=1
    return -1
def chance(way,stand,phase,until,paces=(8,7,6,5,4),tail=45,reach=16.5,standreach=24.5):
    r=[meets(way,stand,phase,p,tail,reach,standreach,until) for p in paces]
    return sum(x>=0 for x in r)/len(r)

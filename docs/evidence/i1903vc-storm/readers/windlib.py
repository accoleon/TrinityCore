"""windlib.py: what a party does round one wind of the ridge, the same measure for the logged parties and for ours.
P[member][second] = (x, y), seconds from the wind's start; the wind lasts 11.2 s."""
import math
PATCH=[(4423.1,-5575.2,6.3,5.2,1),(4402.7,-5531.5,4.1,4.4,2),(4423.1,-5506.5,9.4,9.2,3),(4517.7,-5538.7,11.7,9.0,4),(4499.0,-5533.3,10.4,14.8,4),(4508.0,-5540.0,9.0,7.5,4),(4523.4,-5498.2,9.6,9.2,4),(4533.6,-5515.9,7.1,12.1,4),(4456.5,-5457.8,8.3,7.3,5),(4467.9,-5394.1,5.3,4.9,6),(4488.1,-5344.6,3.6,3.5,7),(4539.8,-5375.1,16.9,6.5,8)]
def patch(p,m=1.0):
    """the index of the shelter (x, y) lies in, m yd round it counted in; None outside"""
    for i,(x,y,a,b,o) in enumerate(PATCH):
        if ((p[0]-x)/(a+m))**2+((p[1]-y)/(b+m))**2<=1: return i
def at(P,m,s):
    for d in (0,-1,1,-2,2):
        if s+d in P[m]: return P[m][s+d]
def past(p): return p[0]*0.45399+p[1]*0.89101+2978.3>=0
def dist(P,a,b,s):
    p,q=at(P,a,s),at(P,b,s)
    return math.dist(p,q) if p and q else None
def cycle(P,T,H,label):
    """one line per wind, and the seconds of it healer and tank are over 40 yd apart"""
    D=[(s,dist(P,T,H,s)) for s in range(-10,12)]
    far=sum(d is not None and d>40 for s,d in D if s>=0)
    before=sum(d is not None and d>40 for s,d in D if s<0)
    where={}
    for m in P:
        q=[patch(at(P,m,s)) if at(P,m,s) else None for s in range(0,12)]
        c=[x for x in q if x is not None]; best=max(set(c),key=c.count) if c else None
        # the second from which it stands in that shelter
        into=next((s for s in range(-20,12) if at(P,m,s) and patch(at(P,m,s))==best and best is not None),None)
        out=sum(x is None for x in q)
        where[m]=(best,into,out)
    return D,far,before,where

import math
P=[(4161.43,-5116.5),(4167.58,-5133.18),(4194.32,-5151.53),(4167.58,-5133.18),(4161.43,-5116.5),(4162.13,-5090.81),(4166.99,-5071.39),(4162.13,-5090.81)]
D=[0,0,5.3,0,0,0,5.3,0]
def track():
    out=[];t=0
    for i in range(len(P)):
        a,b=P[i],P[(i+1)%len(P)]
        out.append((t,a)); t+=D[i]; out.append((t,a)); t+=math.dist(a,b)/2.5
    return out,t
TR,L=track()
def pat(t):
    t%=L
    for i in range(len(TR)):
        t0,a=TR[i]; t1,b=TR[(i+1)%len(TR)]
        if i==len(TR)-1: t1=L
        if t0<=t<=t1: f=(t-t0)/(t1-t0) if t1>t0 else 0; return (a[0]+f*(b[0]-a[0]),a[1]+f*(b[1]-a[1]))
def walk(w,sp):
    out=[(0,w[0])]
    for a,b in zip(w,w[1:]): out.append((out[-1][0]+math.dist(a,b)/sp,b))
    return out
def at(k,t):
    for (t0,a),(t1,b) in zip(k,k[1:]):
        if t<=t1: f=(t-t0)/(t1-t0) if t1>t0 else 0; return (a[0]+f*(b[0]-a[0]),a[1]+f*(b[1]-a[1]))
    return k[-1][1]

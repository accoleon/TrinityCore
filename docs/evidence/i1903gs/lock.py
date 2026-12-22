"""Swings a minute of a 2.6 s main hand and a 1.8 s off hand by haste factor, with the 200 ms push and without, 10 ms ticks."""
def sim(f,push,T=600000,dt=10,mh=2600,oh=1800):
    a=b=0; n=[0,0]
    for t in range(0,T,dt):
        a=max(0,a-dt); b=max(0,b-dt)
        if a==0:
            if push and b<200: b=200
            n[0]+=1; a=int(mh/f)
        if b==0:
            if push and a<200: a=200
            n[1]+=1; b=int(oh/f)
    return [x*60000/T for x in n]
for f in(1.9,2.2,2.6,3,3.5,4,4.4,4.8,5.2): p,q=sim(f,1),sim(f,0); print(f,p,q,'main %.2f off %.2f of the free rate'%(p[0]/q[0],p[1]/q[1]))

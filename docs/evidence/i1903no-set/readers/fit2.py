import sys; sys.path.insert(0,'/tmp/no')
from sim import *
def sim2(c,W=(.8,.6,.28),sc='model',share=.75,dt=.5,lead=0,st_=None):
    row=c['row']; a=row['aoe_exp']; hp=[x['hp'] for x in c['C']]; n0=len(hp); far=c['yd']>40
    runs=row.get('burst_runs',0) if c['own'] else 0; ll=row.get('lust_left_s',0) if c['own'] else 0; ready=row.get('burst_ready',0) if c['own'] else 0
    pace0=n0**a*(1.3 if ll>0 else 1)*over(row,max(.34,runs)); meas=sum(x['rate'] for x in c['C'])
    k=meas/(row['d1']*pace0)
    d1=row['d1']*{'model':1,'meas':k,'min':min(1,k),'sqrt':k**.5,'clamp':max(.6,min(1.5,k))}[sc]
    D=[200]*n0;t=0; draw=c['draw']; walk=c['walk']
    while t<200:
        live=[i for i in range(n0) if hp[i]>0]
        if not live: break
        stand=t>=draw; n=len(live)+(c['new'] if stand else 0)
        r=runs if t<12 else 0
        o=over(row,min(1,ready+r)) if stand and t<draw+20 else over(row,max(.34,r))
        w=1 if (stand or not far) else W[0] if t<walk/2 else W[1] if t<walk else W[2]
        d=d1*n**a*(1.3 if t<ll else 1)*o*w; foc=max(live,key=lambda i:hp[i])
        for i in live: hp[i]-=d*.7/n*dt
        if not stand: hp[foc]-=d*.3*dt
        t+=dt
        for i in live:
            if hp[i]<=0: D[i]=t
    l=sorted(D); return l[math.ceil(share*n0-1e-9)-1]
if __name__=='__main__':
    cs=cases()
    for sc in('model','sqrt','clamp','min','meas'):
        for W in((.8,.6,.28),(.7,.45,.2),(1,.6,.28)):
            e=[sim2(c,W,sc)-real(c) for c in cs]; r=[abs(x) for x in e]
            print(sc,W,'median err %.1f worst %.0f'%(st.median(r),max(r,key=abs)),'big17 median %.1f'%st.median([abs(sim2(c,W,sc)-real(c)) for c in cs if len(c['C'])>=7]))
    for c in cs:
        arr=c['yd']/7
        print(c['set'],c['route'],c['inst'],f"{c['at']:.0f}s n {len(c['C'])} yd {c['yd']:.0f} said {c['p']['fought_s']:.0f} proj {sim2(c):.0f} clamp {sim2(c,sc='clamp'):.0f} real {real(c):.0f} | after arrival proj {sim2(c)-arr:.0f} real {real(c)-arr:.0f} drew {c['new']}")

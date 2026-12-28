import sys,collections
from pb import *
KS,TP,PB,CI,BOB=casts[121253],casts[100780],casts[119582],casts[1241059],casts.get(115399,[])
el={p for p in PB if any(ty=='removebuff' and abs(x-p)<.12 for x,ty in buffs[1260619])}
avoid=[]; w=float(__import__('os').environ.get('W','4'))
j=0; recent={}
for t,h,src in mel:
    recent[src]=t
    n=sum(1 for v in recent.values() if t-v<=w)
    if h in(0,7): avoid.append((t,n))
def model(name):
    return {'pow':lambda n:1.0*.5**min(n-1,5),'recip':lambda n:1.0/(1+.5*min(n-1,5)),'flat':lambda n:1.0,'zero':lambda n:0}.get(name) or (lambda n:float(name) if n>1 else 1.0)
def run(red,base,maxc,use,ht=True,hasted=True,bob=True,verbose=False):
    ev=[(t,1,3.0) for t in KS]+[(t,1,1.5) for t in TP]+[(t,1,red(n)) for t,n in avoid]+[(t,3,0) for t in use]+[(t,0,0) for t in BOB]
    ev.sort(); q=[] # list of recharge ends (serial)
    viol=[];now=-50;waste=0
    # serial recharge: remaining time of front, count missing
    miss=0;rem=0.0
    for t,k,a in ev:
        dt=t-now; now=t
        def adv(d):
            nonlocal miss,rem,waste
            while miss>0 and d>0:
                if d>=rem: d-=rem; miss-=1; rem=base/(hf(t)) if miss else 0
                else: rem-=d; d=0
            return d
        adv(dt)
        if k==1:
            x=adv(a); waste+=x
        elif k==0:
            if bob=='all': miss=0;rem=0
            elif miss: miss-=1; rem=rem if miss else 0
        else:
            if miss>=maxc:
                viol.append((t,round(rem,1))); # force
                miss-=1; 
            R=base/(hf(t) if hasted else 1)
            if miss==0: rem=R
            miss+=1
            if ht and t in el: adv(4.0)
    return viol,waste
def hf(t): return 1.3*1.02 if up(2825,t) else 1.02
if __name__=='__main__':
    print('avoid',len(avoid),collections.Counter(n for _,n in avoid))
    for name in ['zero','pow','recip','0.1','0.15','0.2','0.25','0.3','0.35','0.4','0.5','flat']:
        v,wa=run(model(name),16.0,2,PB,bob='all'); v2,wa2=run(model(name),72.0,2,CI,ht=False,hasted=False)
        print(name,'PB viol',len(v),'sum',round(sum(x for _,x in v)),'waste',round(wa),'| CI viol',len(v2),'sum',round(sum(x for _,x in v2)),'waste',round(wa2))

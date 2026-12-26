# the rule replayed for the tanks' share defensives with the measured healing counted: which condition keeps it, and how many presses each variant gives
# usage: <directory with on.sqlite (run 4) and ov.sqlite (run 2)>
from base import *
from hold import track,A
import statistics as S,itertools
SP={104:[(22812,45,8),(61336,180,6)],250:[(55233,90,10),(48792,120,8)]}
def run(db,spec,full,healmul,low=90):
    pr=0;mins=0;N=C.Counter();q=[];hq=[]
    for m in A[db]:
        if m['spec']!=spec: continue
        H=m['H'];T=m['T']; mins+=T[-1]/60; rd={s:0 for s,_,_ in SP[spec]}; cov=0; tr=[]
        loss=lambda t,l:sum(h[1] for h in H[bisect.bisect_left(T,t):bisect.bisect_left(T,t+l)])
        hpat=lambda t:m['ph'][max(0,bisect.bisect_right(m['pt'],t)-1)]
        t=0
        while t<T[-1]:
            j=bisect.bisect_left(T,t-3)
            if j<len(T) and T[j]<t+1:
                l=loss(t,8); tr.append(l); hp=hpat(t)
                past=sum(h[4] for h in H[bisect.bisect_left(T,t-4):bisect.bisect_left(T,t)]); heal=max(0,min(12,(hp-hpat(t-4)+past)/4))*healmul
                o=[s for s in SP[spec] if rd[s[0]]<=t]
                if o:
                    N['ready']+=1; st=sorted(tr)
                    if t<cov-1.5: k='covered'
                    elif hp-l+heal*8>low: k='the healing answers it'
                    elif hp>full and loss(t,3)<65: k='full health, no blow'
                    else:
                        k='under the bar'
                        for s,cd,du in o:
                            du=min(du,8); bar=max(40*min(1,cd/90),st[int(len(st)*(1-min(.9,4*du/cd)))] if len(st)>40 else 60)*du/8
                            if loss(t,du)>=bar: k='press'; pr+=1; rd[s]=t+cd; cov=t+du; q.append(hp); hq.append(l); break
                    N[k]+=1
            t+=.5
    return f"{db} {spec} full {full} heal x{healmul} low {low}: {pr/mins:.2f} a min, health {S.median(q) if q else 0:.0f}, 8 s {S.median(hq) if hq else 0:.0f} | "+', '.join(f'{k} {v/N["ready"]:.0%}' for k,v in N.items() if k not in('ready','press'))
if __name__=='__main__':
    for db in A:
        for m in A[db]: track(m)
    for db,sp in(('on',104),('ov',104),('on',250),('ov',250)):
        for f,h in((90,1),(90,.5),(90,0),(95,.5),(95,0),(101,.5)): print(run(db,sp,f,h))

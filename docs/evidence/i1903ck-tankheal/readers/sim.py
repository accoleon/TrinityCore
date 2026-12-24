import random
from collections import defaultdict
def prd_c(p):
    lo,hi=0,p
    for _ in range(60):
        c=(lo+hi)/2; s=0;q=1;n=1
        while q>1e-12 and n<10000:
            h=min(1,c*n); s+=n*q*h; q*=1-h; n+=1
        if 1/s>p: hi=c
        else: lo=c
    return c
c15,c35,c50=prd_c(.15),prd_c(.35),prd_c(.5); print('C',c15,c35,c50)
def sim(mode,N=400000,sh=.65):
    a=b=1; H=defaultdict(lambda:[0,0]); k=0; free=False;F=0
    for i in range(N):
        s=random.random()<sh; hit=False
        if mode=='two':
            if random.random()<c15*a: hit=True;a=1
            else: a+=1
            if s:
                if random.random()<c35*b: hit=True;b=1
                else: b+=1
        elif mode=='one':   # one counter, chance step by spell
            c=c50 if s else c15
            if random.random()<c*a: hit=True;a=1
            else:a+=1
        elif mode=='elseif':  # second roll only when the first missed
            if random.random()<c15*a: hit=True;a=1
            else:
                a+=1
                if s:
                    if random.random()<c35*b: hit=True;b=1
                    else:b+=1
        elif mode=='const': hit=random.random()<(.4475 if s else .15)
        h=H[(s,min(k,6))];h[0]+=1;h[1]+=hit; k=0 if hit else k+1; F+=hit
    print(mode,'free share %.3f'%(F/N),'SotR',[round(H[(True,j)][1]/max(1,H[(True,j)][0]),2) for j in range(7)],'WoG',[round(H[(False,j)][1]/max(1,H[(False,j)][0]),2) for j in range(7)])
for x in ('two','elseif','one','const'): sim(x)
print('log  SotR .17 .36 .57 .62 .77 .87 .88  WoG .09 .15 .17 .23 .24 .18 .50  free share 633/1965=.322 (Lightsmith logs with SotR)')
def shared(cw,sh=.65,N=400000):
    k=1;F=0;H=defaultdict(lambda:[0,0])
    for i in range(N):
        s=random.random()<sh
        p=1-(1-min(1,c15*k))*(1-min(1,c35*k)) if s else min(1,cw*k)
        hit=random.random()<p; h=H[(s,min(k-1,6))];h[0]+=1;h[1]+=hit; k=1 if hit else k+1;F+=hit
    print('shared reset, WoG step %.3f'%cw,'free share %.3f'%(F/N),'SotR',[round(H[(True,j)][1]/H[(True,j)][0],2) for j in range(7)],'WoG',[round(H[(False,j)][1]/H[(False,j)][0],2) for j in range(7)])
shared(c15); shared(.063)

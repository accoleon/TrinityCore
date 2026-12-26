import sys; sys.path.insert(0,'/tmp')
from sim import *
def met(start,pace,tail,reach,wreach=24.5,fight=60):
    lead=107/pace; end=max(lead+fight,LEN/pace)
    for s in range(0,int(end)+1):
        p=patrol(start+s); h=s*pace
        if h>=LEN and math.dist(p,W[-1])<=wreach: return True
        for k in range(5):
            y=h-tail*k/4
            if 0<=y<=LEN and math.dist(p,along(y))<=reach: return True
    return False
for reach in(16.5,19.5):
  for P in((8,6,4),(8,7,6),(8,7,6,5)):
    print('reach',reach,P)
    for st in(75,80,85,88,92,95,96,98,100,104.5,107,112,120,130):
        c=[sum(met(st+w,p,45,reach) for p in P)/len(P) for w in range(0,47,1)]
        best=min(range(0,46,1),key=lambda w:(w+60*c[w]))
        print('  ',st,'now',round(c[0],2),'best wait',best,'chance',round(c[best],2))

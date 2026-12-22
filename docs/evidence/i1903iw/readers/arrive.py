"""arrive.py PKL..: members' yards from the tank at second 0 and the second each is within 12 yd; damage and wipe."""
from common import *
import math
al=[];dd=[]
for f in sys.argv[1:]:
  for s,P in pickle.load(open(f,'rb')).items():
    def at(m,t):
        r=[x for x in P['pos'] if x[1]==m and abs(x[0]-t)<1.2]
        return min(r,key=lambda x:abs(x[0]-t)) if r else None
    o=[]
    for m in ORDER[1:]:
        arr=None
        for t in range(-4,30):
            a,b=at('tank',t),at(m,t)
            if a and b and math.dist(a[2:],b[2:])<12: arr=t;break
        a,b=at('tank',0),at(m,0)
        d=math.dist(a[2:],b[2:]) if a and b else None
        if d is not None: al.append(d)
        dd.append(30 if arr is None else arr)
        o.append(f"{m}:{-1 if d is None else round(d)}/{arr}")
    s5=[round(sum(x[3] for x in P['done'] if a<=x[0]<a+5)/1e6) for a in range(-5,60,5)]
    print(s,' '.join(o),'per5',s5,'wipe',P.get('wipe'))
  print(f,'median yd',round(med(al)),'median arrival',med(dd)); al=[];dd=[]

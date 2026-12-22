"""defs.py PKL..: Celestial Infusion casts of the tank and Astral Shift casts of the healer: second, health at the cast; the tank's lowest health per phase; the row that cast it"""
import sys; sys.path.insert(0,'rd')
from common import *
for f in sys.argv[1:]:
  for n,P in pickle.load(open(f,'rb')).items():
    def H(m,t):
        v=[(x[0],round(100*x[11]/x[8])) for x in P['taken'] if x[1]==m and x[8] and x[11] is not None and x[0]<=t+.05]; return v[-1][1] if v else None
    inf=[(round(x[0],1),H('tank',x[0])) for x in P['casts'] if x[2]==1241059 and -25<x[0]<60]
    fb=[(round(x[0],1),H('tank',x[0])) for x in P['casts'] if x[2]==115203 and -25<x[0]<60]
    ast=[(round(x[0],1),H('healer',x[0])) for x in P['casts'] if x[2]==108271 and -25<x[0]<90]
    rows=[(round(t,1),{k:v for k,v in d.items() if k in('rule','row','line','why','reason','self_hp','hp_pct','health_pct')}) for t,m,k,d in P['other'] if k=='rotation.cast' and d.get('spell')==108271 and -25<t<90]
    low=lambda a,b:min([round(100*x[11]/x[8]) for x in P['taken'] if x[1]=='tank' and x[8] and x[11] is not None and a<=x[0]<b] or [100])
    print(n,'Infusion',inf,'Fort',fb,'| tank low draw',low(-20,0),'0-5',low(0,5),'5-12',low(5,12),'12-20',low(12,20),'| Astral',ast,rows[:1],'dead',[(round(t),m) for t,m,_ in P.get('deaths',[])][:3])

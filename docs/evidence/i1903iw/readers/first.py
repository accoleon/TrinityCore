"""first.py PKL..: per party the first deaths with what hit in 6 s, maximum health; Spirit death, Feasts, enraged Matriarch swings (before Stagger over 1.5 M), Effigies' lives."""
from common import *
import collections
for f in sys.argv[1:]:
  for s,P in pickle.load(open(f,'rb')).items():
    sp=[x[0] for x in P['done'] if x[4]==SPIRIT]
    fe=len({round(x[0]) for x in P['taken'] if x[2]==1238725})
    ef={}
    for x in P['done']:
        if x[4]==EFFIGY and x[0]<90: ef.setdefault(x[5],[x[0],x[0]])[1]=x[0]
    mat=sum(1 for x in P['taken'] if x[1]=='tank' and x[6]==241808 and x[2]==0 and (x[3]+x[4])>1.5e6 and x[0]<60)
    print(s,'Spirit last hit',round(max(sp)) if sp else None,'Feast ticks s',fe,'Effigies',[f"{a:.0f}-{b:.0f}" for a,b in sorted(ef.values())],'Matriarch>1.5M',mat)
    for t,m,_ in P.get('deaths',[])[:3]:
      if t>90: continue
      c=collections.Counter()
      l=[x for x in P['taken'] if x[1]==m and t-6<=x[0]<=t+.1]
      for x in l: c[(x[5],x[2])]+=(x[3]+x[4])/1e3
      h=sum(x[3] for x in P['heal'] if x[1]==m and t-6<=x[0]<=t)/1e3
      print('   ',m,round(t,1),'maxhp',round((l[-1][8] or 0)/1e3) if l else 0,'heal6',round(h),[(k[0].split()[-1],k[1],round(v)) for k,v in c.most_common(4)])

"""deaths.py PKL: each first death's last 6 s: the rows of damage and heal on the victim, health"""
import sys; sys.path.insert(0,"rd")
import sys
from common import *
from names import N
O=pickle.load(open(sys.argv[1],'rb')); K=int(sys.argv[2]) if len(sys.argv)>2 else 1
for s,P in O.items():
    for t,m,d in P.get('deaths',[])[:K]:
        print(f"\n== {s} {m} dies {t:.1f} by {d.get('killer_name')} {N(d['killer_spell']) if d.get('killer_spell') else ''}")
        for x in P['taken']:
            if x[1]==m and t-7<=x[0]<=t+.1 and x[3]+x[4]>0: print(f"  {x[0]:6.1f} {('melee' if x[2] in(0,1) else N(x[2])):22} {x[5][:20]:20} -{x[3]/1e3:.0f} abs {x[4]/1e3:.0f} hp {100*(x[11] or 0)/(x[8] or 1):.0f}% of {(x[8] or 0)/1e6:.2f}M")
        print('   healed in 7 s:',round(sum(x[3] for x in P['heal'] if x[1]==m and t-7<=x[0]<=t)/1e3),'k; healer casts:',[(round(x[0],1),N(x[2]),(x[4] or '')[:4]) for x in P['casts'] if x[1]=='healer' and t-7<=x[0]<=t])

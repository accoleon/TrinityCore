# after each wipe: when each member first stands in the winds' area, hits by the wind (share of health) until the party's next engagement, entry holds
import sqlite3,json,sys,collections
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903hz/work/readers')
from common import *
for P in parties():
    if P.o is None: continue
    H=P.ev("feature='shelter' and type='entry'"); 
    if not H: continue
    rec=[h for h in H if h[5].get('recovery')]
    if not rec: continue
    t0=rec[0][0]; end=t0+120000
    print('==',P.suf,'first hold',round((t0-P.o)/1000),'s')
    for h in rec[:14]: print('  %5.1f'%((h[0]-t0)/1000),P.names[h[1]][:4],h[5]['result'],h[5]['why'],h[5]['phase'],'wind',h[5]['ms_until_wind']//1000,'calm',h[5]['ms_until_calm']//1000,'(%d,%d)'%(h[2] or 0,h[3] or 0))
    a=collections.Counter()
    for t,g,x,y,ty,p in P.ev("feature='damage' and type='taken'"):
        if t0<=t<=end and 'Wind' in (p.get('spell_name') or p.get('source') or ''): a[P.names[g][:4]]+=p['damage']/p['max_hp']*100
    print('  wind % of health:',{k:round(v) for k,v in a.items()})
    print('  deaths:',[(P.names[g][:4],round((t-t0)/1000)) for t,g,*_ in P.ev("feature='death' and type='died'") if t0<=t<=end])

"""p5.py: every closed gather of party runs 4 and 5: chance of a death by the 25 percent rule for the chosen creatures' met set and what happened"""
from lib import *
N=NOW()
import re
for f in F:
    if f['tkey']>760 or not met(f): continue
    d=f['d'];g=met(f);c=chance(N,f);dd=died(f);r=ask(N,f)
    print(f['set'],f['key'][2][-2:],'+%d'%f['level'],'t%.0f'%f['tkey'],'chosen',d['chosen'],'beside',d.get('beside',0),'met',len(g),'chance now %.0f%%'%(100*c),'kill %.0f'%(r[0] or -1),'fight %.0f'%f['o']['fight_s'],'first death',None if dd is None else '%.0f %s'%(dd,f['deaths'][0][1][:4]),'lust',d['lust'],'burst %.1f'%d['burst_ready'],d['route_pulls'],'|',d['candidates'])

# at each Rallying Cry order by group_deadly: the last projection of each member, whole and without Bonespike Slam's hit
from common import *
import re
for P in parties():
    if P['lv']!=24: continue
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    if not H: continue
    T=H[0][1]
    for t0 in [t for t,g,k,p,x,y in P['ev'] if T<=t<=H[0][2] and k=='controller.order' and '"spell":97462' in p and '"issued"' in p and 'group_deadly' in p]:
        M={}; slam={}
        for t,p in c.execute(f"select t,payload from event where run_id=? and feature='timeline' and type in('entry','deadly') and t between ? and ? order by t",(R,P['t0']+(t0-2)*1000,P['t0']+(t0+.6)*1000)):
            d=J(p)
            if d.get('spell')==1235129 and d.get('targets'):
                for n,h in re.findall(r"(\w+) share [\d.]+ impact_ms \d+ hit (\d+)",d['targets']):
                    if n[-2:]==P['s']: slam[n]=float(h)
            if d.get('member','')[-2:]==P['s']: M[d['member']]=d
        print('==',P['s'],H[0][3],'order at',round(t0-T,1))
        for n,d in M.items():
            net=d['damage']-d['deliverable_healing']; mx=net/((d['hp_pct']-d['projection_pct'])/100) if d['hp_pct']!=d['projection_pct'] else 0
            s=slam.get(n,0); print(f"   {SP[n[:4]]} health {d['hp_pct']:.0f}% projected {d['projection_pct']:.0f}% without the slam {d['projection_pct']+100*s/mx:.0f}% (before healing {d['hp_pct']-100*(d['damage']-s)/mx:.0f}%)")

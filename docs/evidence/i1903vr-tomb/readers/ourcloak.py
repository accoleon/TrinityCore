"""ourcloak.py SET...: held members hit by Pulverize off the tank: which own releases stood ready (root_wave), ordered, fired; and every own cast of Cloak of Shadows and Vanish over the fight."""
import sys
from ev import *
from pair import pairs
nm={g:0 for g in()}
for d in sys.argv[1:]:
    for S in base.keys(d):
        for w,ms,b,land,A in pairs(S):
            H=[r for r in S['taken'] if r[4]==1240280 and r[1]!=S['tank'] and abs(r[0]-land)<1]
            for r in H:
                g=r[1];n=S['members'][g][0]
                print(d,S['label'],round(land),S['members'][g][:2],'held' if g in ms else 'free','hit',round((r[5]+(r[6] or 0))/1e3),'hp',r[8] and round(100*r[8]/r[9]),'last tick -%.1f'%(land-ms[g][1]) if g in ms else '')
                for x in S['ev']:
                    if w-4<=x[0]<=land and x[3] in('root_wave','root_order','root_free'):
                        p=x[4];print('    %.1f'%(x[0]-land),x[3],p.get('ready') or (p.get('name'),p.get('target')),p.get('held'),p.get('strike_ms'))

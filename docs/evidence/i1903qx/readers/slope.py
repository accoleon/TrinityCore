"""slope.py: the chance of every decided gather with the tank's reach slope 3 and 2; the refused candidates of each choice."""
from gproj import *
import re,collections as C
tot=C.defaultdict(lambda:[0,0,0])
for s in F['DEC']:
    lv=F['LV'][s]
    for t,d in F['DEC'][s]:
        ref=re.findall(r'(\d+):([\d.]+)/([^/]+)/(\d+)%(\S?)',d['candidates'])
        line=f"{s} +{lv} {t:6.0f} chosen {d['chosen']} pulls {d['route_pulls']} {d['reason']} chance {d['proj_death_chance']:.2f} cand {d['candidates'].strip()[:150]}"
        r=None
        if d['route_pulls'] and not d['patrols']:
            ps=[x.split('.') for x in d['route_pulls'].split(',')]
            tg=[T(lv,ENT[x],0,0,None,i+1) for i,p in enumerate(ps) if int(p[0]) in ROUTE['blood'] for x in ROUTE['blood'][int(p[0])] if x in ENT]
            if len(tg)==d['chosen'] and not d['beside']:
                a=project(L,s,d,tg,d['proj_draw_s'],lust=d['lust']); b=project(L,s,{**d,'tank_reach_slope':2},tg,d['proj_draw_s'],lust=d['lust'])
                line+=f" | slope 3 {a['x']:.3f} tank {a['tank']:.3f} -> slope 2 {b['x']:.3f} tank {b['tank']:.3f}"; q=tot[lv]; q[0]+=a['tank'];q[1]+=b['tank'];q[2]+=1
        print(line)
print(dict(tot))

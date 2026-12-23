"""refused.py: the refused next candidate of each choice with slope 3 and 2, where its creatures are the chosen pulls and the next route pull."""
from gproj import *
import re
n=0
for s in F['DEC']:
    lv=F['LV'][s]; seen=set()
    for t,d in F['DEC'][s]:
        ref=[x for x in re.findall(r'(\d+)(p?):([\d.]+)/([^/]+)/(\d+)%(\w*)([+-])',d['candidates']) if x[6]=='-' and 'spikes' not in x[5]]
        if not ref or not d['route_pulls'] or (s,round(t/8)) in seen: continue
        seen.add((s,round(t/8))); have=[int(x.split('.')[0]) for x in d['route_pulls'].split(',')]
        nxt=max(have)+1; 
        if nxt not in ROUTE['blood'] or d['reason']=='forced': continue
        ps=sorted(set(have))+[nxt]; tg=[T(lv,ENT[x],0,0,None,i+1) for i,p in enumerate(ps) if p in ROUTE['blood'] for x in ROUTE['blood'][p] if x in ENT]
        a,b=[project(L,s,{**d,'tank_reach_slope':z},tg,d['proj_draw_s']+5,lust=d['lust']) for z in(3,2)]; n+=1
        lim=d['max_death_chance']; print(s,'+%d'%lv,round(t),'chosen',d['chosen'],'refused',ref[0][0]+ref[0][1],'row %s%%'%ref[0][4],'limit %.2f'%lim,'| replay n%d slope 3 %.2f slope 2 %.2f'%(len(tg),a['x'],b['x']),'TAKEN NOW' if b['x']<=lim<a['x'] else '')

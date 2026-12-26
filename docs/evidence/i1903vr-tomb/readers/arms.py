"""arms.py: what a free damage dealer does between its release and Pulverize in the named fights: place, target, orders, damage by target each second."""
import sys
from ev import *
from sec import at
import math
for lab,land,spec in(('wcca',365,71),('wddb',365,71),('wdyf',456,71),('wccc',355,71),('wcce',359,71),('wcca',365,262)):
    S=next(s for s in base.keys(lab[:2]) if s['label']==lab[2:]);g=next(g for g,m in S['members'].items() if m[1]==spec)
    L=[r[0] for r in S['taken'] if r[4]==1240280 and abs(r[0]-land)<3];land=L[0] if L else land
    from pulv import av
    A=av(S);un=lambda u:(S['unit'].get(u,('?','?'))[1] or '?')[:18]
    print('==',lab,round(land,1),S['members'][g][0],'tank',S['members'][S['tank']][0])
    for s in range(-11,2):
        t=land+s;p,a,T=at(S,g,t),at(S,A,t),at(S,S['tank'],t);D=C.Counter()
        for r in S['dealt']:
            if r[1]==g and t<=r[0]<t+1: D[un(r[2])]+=r[5]
        tb=[round(math.dist(at(S,u,t,1),a)) for u in S['pos'] if S['unit'].get(u,(0,))[0]==246591 and at(S,u,t,1) and a]
        print('  %d'%s,'to Avatar',round(math.dist(p,a)) if p and a else None,'to tank',round(math.dist(p,T)) if p and T else None,'tombs at',tb,{k:round(v/1e3) for k,v in D.most_common(4)})
    for x in S['ev']:
        if x[1]==g and land-10.5<=x[0]<=land+.3 and x[3] in('order','root_free','hazard','target_switch','stand','walk') :
            q=x[4]
            if x[3]=='hazard' and q.get('what') in('reach_seen','place') or q.get('kind') in('defensive','burst') : continue
            print('    %.1f'%(x[0]-land),x[2],x[3],{k:v for k,v in q.items() if k in('kind','state','reason','need','why','target_name','target_entry','spell_name','what','priority','name','role','path_yd','cause')and v not in('',0,None)})

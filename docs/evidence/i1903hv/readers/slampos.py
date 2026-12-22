# members' distance and bearing off the middle line at the first Bonespike Slam's cast, and the walk out of its 120 degree cone (7 yd a second)
from common import *
for P in parties():
    if P['lv']!=24: continue
    H=[e for e in P['enc'] if 'Hoard' in e[0]]
    if not H: continue
    T=H[0][1]; r=None
    for t,p in c.execute("select t,payload from event where run_id=? and feature='timeline' and type like 'enemy_cast%' and t between ? and ? order by t",(R,P['t0']+(T+90)*1000,P['t0']+(T+112)*1000)):
        d=J(p)
        if d.get('spell')==1235129 and d.get('instance_id')==P['inst'] and 'caster_x' in d: r=(t,d); break
    if not r: print(P['s'],'no slam cast'); continue
    t1,d=r; pos={}
    for g in P['M']:
        z=c.execute("select x,y from event where run_id=? and guid=? and x is not null and t between ? and ? order by abs(t-?) limit 1",(R,g,t1-1500,t1+300,t1-500)).fetchone()
        if z: pos[P['M'][g]]=z
    v=pos.get('Brew'); out={}
    for m,(x,y) in pos.items():
        dx,dy=x-d['caster_x'],y-d['caster_y']; dist=math.hypot(dx,dy)
        off=abs(math.remainder(math.atan2(dy,dx)-math.atan2(v[1]-d['caster_y'],v[0]-d['caster_x']),2*math.pi)) if v else 0
        inside=off<=math.pi/3; out[m]=(round(dist),round(math.degrees(off)),round(.5+(dist*math.sin(math.pi/3-off)+1)/7,1) if inside else 'outside')
    o=[round((t-P['t0'])/1000-T,1) for t,p in c.execute("select t,payload from event where run_id=? and type='order' and payload like '%group_deadly%' and payload like '%\"spell\":97462%' and payload like '%issued%' and t between ? and ?",(R,P['t0']+(T+90)*1000,P['t0']+(T+112)*1000)) if J(p).get('bot','')[-2:]==P['s']]
    print(P['s'],'cast at',round((t1-P['t0'])/1000-T,1),'(yd, degrees off, seconds to leave)',out,'| group_deadly order',o)

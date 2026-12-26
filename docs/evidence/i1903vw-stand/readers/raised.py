"""raised.py DB: members under a strike on a point whose way out was refused as too far: where they stood, whether they were struck."""
from common import *
n=0
for k,v in KEYS.items():
    seen=[]
    for t,g,p in rows(k,'spacing','step_back'):
        if p.get('what')!='escape_too_far' or not p.get('point'): continue
        if any(a==g and t-b<4000 for b,a in seen): continue
        seen.append((t,g));n+=1
        x,y,z=c.execute("select x/100.0,y/100.0,z/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(v[1],g,t)).fetchone()
        rj=[q for a,h,q in rows(k,'steer','walk_reject',t-60,t+60,g) if q.get('caller')=='hazard']
        out=[(q.get('what'),round((a-t)/1000,2)) for a,h,q in rows(k,'avoid','hazard',t,t+3500,g) if q.get('what') in('strike_step','strike_jump','ground')]
        fl=[(q.get('how'),round((a-t)/1000,2)) for a,h,q in rows(k,'floor','leave',t,t+3500,g)]
        hit=c.execute("select spell,original,health_removed,round((t-?)/1000.0,2) from damage_taken where run_id=? and guid=? and t between ? and ? and original>600000",(t,v[1],g,t,t+3600)).fetchall()
        mv=c.execute("select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(v[1],g,t+2800)).fetchone()
        ph=[round(math.hypot(q['end_x']-x,q['end_y']-y),1) for q in rj if 'end_x' in q][:1]
        print(v[0],v[5],round(sec(k,t),1),who(g),p.get('spell'),'at',round(x,1),round(y,1),round(p.get('bot_z',z),1),'rej path/long/floor/los',p.get('rejected_path'),p.get('rejected_long'),p.get('rejected_floor'),p.get('rejected_los'),'late',p.get('rejected_late'),'reasons',sorted({(q.get('reason'),round(q.get('detail',0) or 0,1)) for q in rj})[:3],'neighbour z',round(p.get('path_z',0),1),'moved %.1f'%math.hypot(mv[0]-x,mv[1]-y),out[:3],fl[:2],'HIT' if hit else '',hit[:2])
print('strikes with no way out',n)

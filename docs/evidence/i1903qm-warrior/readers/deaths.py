from lib import *
import pickle
names={}
def one(d,rn,i,st,en,m,p):
    w=next((g for g,s,_,_ in m if s==71),None)
    if not w: return
    tk=next(g for g,_,r,_ in m if r=='tank'); h=next(g for g,_,r,_ in m if r=='healer')
    U=dict(d.execute('select id,name from unit'))
    D_=d.execute('select t,guid,spell,source,health_removed,max_hp,killed,x,y from damage_taken where run_id=? and instance_id=? and killed>0 and t>=? order by t',(rn,i,st)).fetchall()
    last=-1e9
    for t,g,sp,src,hr,mh,_,x,y in D_:
        first=t-last>30000; last=t
        if g!=w: continue
        s=(t-st)/1000
        P=lambda g2:d.execute('select x/100.0,y/100.0,hp*100.0/max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(rn,g2,t)).fetchone()
        a,b,c=P(w),P(tk),P(h); dd=lambda a,b:math.hypot(a[0]-b[0],a[1]-b[1])
        print(f'\n## {p} inst {i} {s:.1f}s {"FIRST" if first else "later"} spell {sp} by {U.get(src)} | tank {dd(a,b):.0f} yd healer {dd(a,c):.0f} yd')
        for tt,sp2,sr,hr2,ab,hp in d.execute('select t,spell,source,health_removed,absorbed,hp*100.0/max_hp from damage_taken where run_id=? and guid=? and t between ? and ? order by t',(rn,w,t-6000,t)): 
            if hr2 and hr2>30000: print(f'   {(tt-t)/1000:+.2f} hit {sp2} {U.get(sr)} -{hr2/1000:.0f}k (abs {(ab or 0)/1000:.0f}k) hp {hp:.0f}%')
        for tt,f,ty,pl_ in d.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? and (type in('move_ability','defensive_order','defensive_worth','defensive_hold','defensive_hit','external_wait','pack_storm','walk') or (type='cast_verified') or (type='hazard' and payload like '%walk_%')) order by t",(rn,w,t-9000,t+50)):
            j=json.loads(pl_)
            keep={k:j[k] for k in('what','name','why','result','walk_yd','spell','held','ready','projected_pct','driver_spell','orders','order_state','hp_pct','lost_pct','ahead_pct','ahead_3s_pct','caller','no_defensive','used') if k in j and j[k] not in('',0,None)}
            print(f'   {(tt-t)/1000:+.2f} {ty}',{k:(round(v,1) if isinstance(v,float) else v) for k,v in keep.items()})
    
for p in OURS:
    for d,rn,i,st,en,m in keys(p): one(d,rn,i,st,en,m,p)

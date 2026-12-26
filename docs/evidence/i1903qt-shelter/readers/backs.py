"""backs.py [SECONDS_BEFORE] DB..: every hold for a coming ground strike whose member was inside that strike's radius afterwards and before it landed: its position every half second, and what moved it (steer, chase, movement and spell rows) from the hold on"""
import sqlite3,sys,json,collections as C,math
kinds=C.Counter()
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    K={i:s for i,s in c.execute('select instance_id,started_ms from keystone_run where run_id=?',(R,))}
    ro=dict(c.execute('select guid,role||" "||spec from keystone_member')); H={}; first={}
    for t,i,g,p in c.execute("select t,instance_id,guid,payload from event_row where run_id=? and feature='avoid' and type='hazard' and (payload like '%\"strike_hold\"%' or payload like '%\"what\":\"ground\"%') order by t",(R,)):
        p=json.loads(p); k=(g,p['spell_id'],round(p['hazard_x'],1),round(p['hazard_y'],1))
        if p['what']=='strike_hold': H[k]=(t,t+p['lands_in_ms'],p['hazard_yd']); 
        elif k in H and t<H[k][1] and p.get('point') and p['hazard_yd']<p['radius'] and i in K:
            a=H.pop(k)
            print(f"{f} i{i} {(a[0]-K[i])/1e3:.2f} {ro.get(g)} {p['spell']} {p['spell_id']} r{p['radius']:.1f} held at {a[2]:.2f} yd, inside {p['hazard_yd']:.2f} yd {t-a[0]} ms later, {a[1]-t} ms before it lands")
            for q,fe,ty,x,y,pl in c.execute("select t,feature,type,x,y,payload from event_row where guid=? and t between ? and ? and feature not in ('damage','heal','rotation') order by t",(g,a[0]-400,t+50)):
                d=math.hypot(x-p['hazard_x'],y-p['hazard_y']) if x else -1
                print(f'      {q-a[0]:5d} {d:5.2f} {fe}.{ty} {pl[:230]}')

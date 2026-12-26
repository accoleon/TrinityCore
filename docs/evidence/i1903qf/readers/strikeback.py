"""strikeback.py DB..: per wave, the times a member that held for a coming ground strike (avoid strike_hold, outside its radius) was found inside that same strike's radius afterwards and before it landed, by who and how long before the landing"""
import sqlite3,sys,json,collections as C
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    K={i:s for i,s in c.execute('select instance_id,started_ms from keystone_run where run_id=?',(R,))}
    H={}; n=0; back=[]
    for t,i,g,p in c.execute("select t,instance_id,guid,payload from event_row where run_id=? and feature='avoid' and type='hazard' and (payload like '%\"strike_hold\"%' or payload like '%\"what\":\"ground\"%') order by t",(R,)):
        p=json.loads(p); k=(g,p['spell_id'],round(p['hazard_x'],1),round(p['hazard_y'],1))
        if p['what']=='strike_hold': n+=1; H[k]=(t,t+p['lands_in_ms'],p['hazard_yd'])
        elif k in H and t<H[k][1] and p.get('point') and p['hazard_yd']<p['radius'] and i in K:
            a=H.pop(k); hit=c.execute('select max(health_removed*100/max_hp) from damage_taken where run_id=? and guid=? and spell=? and t between ? and ?',(R,g,p['spell_id'],a[1]-300,a[1]+400)).fetchone()[0]
            back.append((i,round((t-K[i])/1e3,1),p['spell'],g,round(a[2],1),round(p['hazard_yd'],1),a[1]-t,hit))
    print('==',f,'holds',n,'found back inside',len(back),'hit then',sum(b[-1] is not None for b in back))
    print('   by spell',C.Counter(b[2] for b in back).most_common(6)); print('   hit',[b for b in back if b[-1] is not None][:12])

# dc_ele2.py <db>..: when each Elemental Shaman uses which defensive, its health and the driver of the projection
import sqlite3,sys,json,collections
SP={108271:'Astral Shift',198103:'Earth Elemental',108270:'Stone Bulwark'}
D=collections.Counter(); n=0
for f in sys.argv[1:]:
    db=sqlite3.connect('file:%s?mode=ro'%f,uri=True); R=db.execute("select max(run_id) from keystone_run").fetchone()[0]
    print('==',f.split('/')[-1])
    for kid,i,rt,t0,g in db.execute("select k.id,k.instance_id,k.route,k.started_ms,m.guid from keystone_run k join keystone_member m on m.keystone_run=k.id where k.run_id=? and m.spec=262 order by k.id",(R,)).fetchall():
        out=[]
        for t,ty,p in db.execute("select t,type,payload from event_row where run_id=? and guid=? and t>=? and type in('defensive','throw_answer') order by t",(R,g,t0)):
            d=json.loads(p)
            if ty=='defensive':
                dr=(d.get('drivers') or '').split(' + ')[0]; import re
                m=re.search(r"spell (\d+) '([^']*)'",dr); who=m.group(2)+' '+m.group(1) if m else ('melee' if 'melee' in dr else dr[:40] or '-')
                nm=SP.get(d['spell'],d['spell_name']); D[(nm,who)]+=1
                out.append('%d %s %.0f%% [%s]'%((t-t0)/1000,nm,d['hp_pct'],who))
            elif d.get('what') not in(None,'none','defensive'): out.append('%d %s %.0f%% [throw %s]'%((t-t0)/1000,d['what'],d['hp_pct'],d['driver_spell']))
        print(' key',kid,'; '.join(out))
print('drivers'); 
for k,v in D.most_common(14): print('  ',v,*k)

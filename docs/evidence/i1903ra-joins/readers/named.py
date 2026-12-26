"""For each unplanned-join candidate: every pull event that names its spawn from 40 s before to 3 s after it began to fight. named.py JSON=ARCHIVE..."""
import sqlite3,sys,json
for a in sys.argv[1:]:
    f,p=a.split('=',1); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    for r in json.load(open(f)):
        i,s=c.execute('select instance_id,started_ms from keystone_run where id=?',(r['key'],)).fetchone(); b=s+r['t']*1000; o=[]
        for t,ty,pl in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='pull' and t between ? and ? order by t",(R,i,b-40000,b+3000)):
            j=json.loads(pl)
            if ty=='engaged' or str(r['spawn']) not in pl: continue
            how=j.get('result') or j.get('reason') or j.get('kind') or ''
            o.append(f"{(t-b)/1000:+.1f} {ty}/{how}{'' if j.get('spawn_id')==r['spawn'] else '*'}")
        print(r['set'],'k%d'%r['key'],r['route'][-8:],r['t'],r['name'],str(r['spawn'])[-3:],'plan',r['plan'],'|',' ; '.join(o[-8:]))

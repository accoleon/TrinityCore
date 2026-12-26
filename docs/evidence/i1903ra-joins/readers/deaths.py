"""Deaths to a second, by key: second, member, killer, what stood ready. deaths.py NAME=ARCHIVE ... [--full]"""
import sqlite3,sys,json,collections as C
for a in sys.argv[1:]:
    if a.startswith('--'): continue
    n,p=a.split('=',1); d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); R=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    ks=d.execute('select id,route,instance_id,started_ms from keystone_run where run_id=? order by id',(R,)).fetchall(); tot=0; clean=0
    for k,rt,i,s in ks:
        q=[(round((t-s)/1000,1),b,json.loads(j)) for t,b,j in d.execute("select t,(select name from unit u where u.guid=event_row.guid limit 1),payload from event_row where run_id=? and instance_id=? and feature='death' and type='died' order by t",(R,i))] 
        q=[x for x in q if 0<=x[0]<=420]; tot+=len(q); clean+=not q
        if '--full' in sys.argv:
            for t,b,j in q: print(n,k,rt,t,b,j.get('killer_name'),'spell',j.get('spell') or j.get('killer_spell'),'ready',j.get('ready'))
    print(n,'keys',len(ks),'deaths',tot,'keys without',clean)

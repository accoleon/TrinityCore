import sqlite3,json,datetime,sys,glob
db=sys.argv[1]; Q=[65939,66055,65898,66117,65691,49452,86565,66044,66056]
c=sqlite3.connect('file:%s?mode=ro'%db,uri=True)
f=lambda t:datetime.datetime.fromtimestamp(t/1000).strftime('%H:%M:%S')
run=int(sys.argv[2]) if len(sys.argv)>2 and sys.argv[2]!='-' else c.execute('select max(run_id) from run').fetchone()[0]
pat=sys.argv[3] if len(sys.argv)>3 else '%yon%'
for g,n in c.execute("select guid,name from bot where name like ? order by name",(pat,)).fetchall():
    s=[]
    t0=c.execute("select min(t) from event_row where guid=? and run_id=?",(g,run)).fetchone()[0]
    for t,ty,p in c.execute("select t,type,payload from event_row where guid=? and run_id=? and type in ('accepted','turned_in','given_up','failed','died','mechanic_skip') order by t",(g,run)):
        d=json.loads(p)
        if ty=='died': s.append(f"{f(t)} DIED by {d.get('killer_entry')} {d.get('killer_name')} att{d.get('attackers')} q{d.get('quest_id')} s{d.get('step')}")
        elif ty=='failed': s.append(f"{f(t)} FAILED s{d.get('step')} q{d.get('quest_id')} {d.get('reason')} {str(d.get('detail'))[:140]}")
        elif (d.get('quest') or d.get('quest_id')) in Q or ty in('mechanic_skip',): s.append(f"{f(t)} {ty} {d.get('quest') or d.get('quest_id')}")
    last=c.execute("select t,x,y,z,payload from event_row where guid=? and run_id=? and type='open' and feature='step' order by t desc limit 1",(g,run)).fetchone()
    L=json.loads(last[4]) if last else {}
    objs=c.execute("select payload from event_row where guid=? and run_id=? and type='objective' order by t desc limit 1",(g,run)).fetchone()
    print(n,g,'start',f(t0) if t0 else None,'| step',L.get('step'),L.get('action'),L.get('quest_id'),'@',last and (round(last[1]or 0),round(last[2]or 0),round(last[3]or 0)),'| obj',objs and objs[0][:110])
    for x in s: print('    ',x)

"""updates.py FILE.sqlite...: world updates in each minute of the keys (calls of bot_mgr_update in a 60 s window), the longest of them, and the gaps of 1 s and more between two rows of a party."""
import sqlite3,sys,json,pathlib
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True);run,a=c.execute('select run_id,min(started_ms) from keystone_run group by run_id order by run_id desc').fetchone();o=[]
    for t,p in c.execute("select t,payload from event_row where run_id=? and feature='perf' and type='window' and t>=? order by t",(run,a)):
        d=json.loads(p)
        if d['timer']=='bot_mgr_update': o.append((round((t-a)/60000,1),round(d['calls']/d['window_s']),d['max_us']//1000))
    g=0
    for k,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
        ts=[t for t, in c.execute('select distinct t from member_sample where run_id=? and instance_id=? and t between ? and ? order by t',(run,ins,s,s+330000))];g+=sum(b-x>=1000 for x,b in zip(ts,ts[1:]))
    print(pathlib.Path(f).stem,'minute: updates a second (longest, ms):',' '.join(f'{m}: {n} ({x})' for m,n,x in o[:8]),'| party gaps of 1 s and more in the first 330 s',g)

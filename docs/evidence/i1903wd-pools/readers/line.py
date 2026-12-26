"""line.py ARCHIVE...: medians over the keys of the second at which the forces and pulls stand, the deaths before second 300, the damage a second in the first 200 s and the combat time"""
import sqlite3,sys,json,statistics as S,collections
for d in sys.argv[1:]:
    c=sqlite3.connect('file:%s?mode=ro'%d,uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    N=collections.defaultdict(list); dm=[]; L=[]
    for kid,inst,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
        m=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(kid,)).fetchall()); q=','.join(map(str,m))
        w=c.execute(f"select t/20000-?/20000,sum(amount) from damage_done where run_id=? and guid in ({q}) and t between ? and ? group by 1",(st,run,st,st+240000)).fetchall()
        for b,a in w: N[b].append(a/20/1e6)
        L.append((list(m.values())[0][-2:],[round((t-st)/1000) for t, in c.execute(f"select t from event_row where run_id=? and guid in ({q}) and feature='pull' and type='engaged' and t<? order by t",(run,st+260000))]))
    print(d); print({b*20:round(S.median(v),2) for b,v in sorted(N.items())}); 
    for l in L[:16]: print(l[0],l[1])

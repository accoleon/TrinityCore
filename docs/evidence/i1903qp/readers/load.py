# The Hoardmonger's pulls of the recorded +24 keys, one pickle per pull: every event of its five members and of their party.
import sqlite3,json,pickle,sys,os
D='/home/accoleon/.claude-personal/jobs/25936b7b/tmp/'
P=[]
for f,r in (('qf',2),('po',2),('no',3)):
    c=sqlite3.connect(f'file:{D}{f}.sqlite?mode=ro&immutable=1',uri=True); c.row_factory=sqlite3.Row
    enc=c.execute("select * from encounter where run_id=? and name like '%Hoardmonger%' order by opened_ms",(r,)).fetchall()
    for e in enc:
        pl=c.execute("select * from encounter_player where encounter=?",(e['id'],)).fetchall()
        lv=None
        P.append(dict(set=f,enc=dict(e),players=[dict(x) for x in pl]))
        print(f,e['id'],e['result'],e['instance_id'],e['opened_ms'],(e['ended_ms']-e['opened_ms'])/1000,[x['name'] for x in pl],[round(x['item_level'] or 0) for x in pl][:1])
pickle.dump(P,open('encs.pkl','wb'))
c=sqlite3.connect(f'file:{D}qf.sqlite?mode=ro&immutable=1',uri=True)
print(c.execute("select feature,type,count(*) from event where run_id=2 group by 1,2 order by 3 desc limit 90").fetchall())
print(c.execute("select sql from sqlite_master where type='index'").fetchall())
print(c.execute("select payload from event where run_id=2 and type like '%keystone%' or type like '%challenge%' limit 3").fetchall())

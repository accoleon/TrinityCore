import sqlite3,json,sys
c=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'+__import__('os').environ.get('SET','zba')+'.sqlite?mode=ro',uri=True)
K={r[0]:(r[1],r[2][-8:]) for r in c.execute("select instance_id,started_ms,route from keystone_run")}
P={i:{r[0]:r[1] for r in c.execute("select distinct b.guid,b.name from bot b where b.name like ?",('%a'+'abcdefghijklmn'[i-1],))} for i in K}
key=lambda s:'abcdefghijklmn'.index(s[1])+1

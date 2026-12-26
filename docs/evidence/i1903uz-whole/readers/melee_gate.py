import sqlite3,sys
c=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True)
for k,run in c.execute('select id,run_id from keystone_run').fetchall():
    g=','.join(str(r[0]) for r in c.execute('select guid from keystone_member where keystone_run=?',(k,)))
    n=c.execute('select name from keystone_member where keystone_run=? limit 1',(k,)).fetchone()[0][-2:]
    x=c.execute(f"select count(*) from event_row where run_id=? and guid in ({g}) and feature='pull' and type='melee_gate' and json_extract(payload,'$.why')='walk_path' and json_extract(payload,'$.result')='stand'",(run,)).fetchone()[0]
    print(n,x,end='; ')
print()

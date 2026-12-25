import sqlite3
db=sqlite3.connect('file:/tmp/nl/w/bots-events.sqlite?mode=ro',uri=True)
print(db.execute("select sql from sqlite_master where name='damage_taken'").fetchone()[0][-500:]); print([x[0] for x in db.execute("select name from sqlite_master where type='table' and sql like '%absorb%'")])
print(db.execute("select sql from sqlite_master where name like '%absorb%'").fetchall())
run=db.execute('select max(run_id) from keystone_run').fetchone()[0]
print(db.execute('select spell,count(*),sum(amount),sum(effective),sum(absorbed) from heal_done where run_id=? and spell in (432607,432496,432502) group by 1',(run,)).fetchall())

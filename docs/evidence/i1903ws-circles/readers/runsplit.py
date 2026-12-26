"""runsplit.py ARCHIVE OUT: the archive with only the keystone runs of its last server run, for the readers that go by keys."""
import sqlite3,sys,shutil
shutil.copy(sys.argv[1],sys.argv[2]); c=sqlite3.connect(sys.argv[2])
r,=c.execute('select max(run_id) from keystone_run').fetchone()
c.execute('delete from keystone_member where keystone_run in (select id from keystone_run where run_id<>?)',(r,)); c.execute('delete from keystone_run where run_id<>?',(r,)); c.commit(); print('run',r,'keys',c.execute('select count(*) from keystone_run').fetchone()[0])

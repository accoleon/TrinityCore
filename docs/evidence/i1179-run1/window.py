"""Copy the bot/event rows of a bots-events store from t0 (ms) on into a new file: window.py <src> <dst> <t0>."""
import sqlite3, sys
src, dst, t0 = sys.argv[1], sys.argv[2], int(sys.argv[3])
s = sqlite3.connect('file:' + src + '?mode=ro', uri=True)
d = sqlite3.connect(dst)
for (sql,) in s.execute("select sql from sqlite_master where tbl_name in ('bot','event') and sql is not null order by type desc"):
    d.execute(sql)
for tbl, where in (('bot', ''), ('event', ' where t >= ?')):
    n = len(s.execute(f"select * from {tbl} limit 1").description)
    d.executemany(f"insert into {tbl} values ({','.join('?' * n)})", s.execute(f"select * from {tbl}{where}", (t0,) if where else ()))
d.commit()
print(d.execute("select count(*), min(t), max(t) from event").fetchone())

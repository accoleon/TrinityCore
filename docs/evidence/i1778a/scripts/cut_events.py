#!/usr/bin/env python3
"""Cut a side's window out of a stack's bots-events.sqlite.

usage: cut_events.py <src.sqlite> <out.sqlite> --since-ms MS --until-ms MS

Keeps `run`, `bot`, the `event` rows between the two times and the `encounter*` rows of the encounters opened in them
(same schema as the source), so scripts/dispel_pulls.py reads the cut as it reads the source."""
import argparse
import sqlite3

ap = argparse.ArgumentParser()
ap.add_argument("src")
ap.add_argument("out")
ap.add_argument("--since-ms", type=int, required=True)
ap.add_argument("--until-ms", type=int, required=True)
a = ap.parse_args()
src = sqlite3.connect(f"file:{a.src}?mode=ro", uri=True)
out = sqlite3.connect(a.out)
tables = [r[0] for r in src.execute("select name from sqlite_master where type='table' and name not like 'sqlite_%'")]
for name, sql in src.execute("select name, sql from sqlite_master where type='table' and name not like 'sqlite_%'"):
    out.execute(sql)
where = {"event": ("t between ? and ?", (a.since_ms, a.until_ms)), "encounter": ("opened_ms between ? and ?", (a.since_ms, a.until_ms))}
enc_ids = [r[0] for r in src.execute("select id from encounter where opened_ms between ? and ?", (a.since_ms, a.until_ms))]
for t in tables:
    cols = [r[1] for r in src.execute(f"pragma table_info({t})")]
    q = f"select * from {t}"
    args = ()
    if t in where:
        q += " where " + where[t][0]
        args = where[t][1]
    elif t.startswith("encounter_"):
        q += f" where encounter in ({','.join(str(i) for i in enc_ids) or 'NULL'})"
    rows = src.execute(q, args).fetchall()
    out.executemany(f"insert into {t} values ({','.join('?' * len(cols))})", rows)
    print(f"{t}: {len(rows)} row(s)")
out.commit()
out.close()

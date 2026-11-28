#!/usr/bin/env python3
"""Item 1261 party run: per bot, the lowest telemetry z in the Den of Nalorakk walkway/arena box (x 4880-5060, y -4900..-4800,
map 2825) since a UTC start, the rows below z -60 there, and every Movement.z.jump row in the box.
usage: party-z.py <bots-events.sqlite> <start 'YYYY-MM-DD HH:MM:SS' UTC>"""
import sqlite3, sys, datetime
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
t0 = int(datetime.datetime.strptime(sys.argv[2], "%Y-%m-%d %H:%M:%S").replace(tzinfo=datetime.timezone.utc).timestamp() * 1000)
box = "e.map=2825 AND e.x BETWEEN 4880 AND 5060 AND e.y BETWEEN -4900 AND -4800 AND e.t >= ?"
for r in db.execute(f"SELECT b.name, round(min(e.z),1), round(max(e.z),1), sum(e.z < -60), count(*) FROM event e JOIN bot b ON b.guid=e.guid WHERE {box} GROUP BY b.name ORDER BY b.name", (t0,)):
    print("bot_z", *r)
print("rows_below_-60", db.execute(f"SELECT count(*) FROM event e WHERE {box} AND e.z < -60", (t0,)).fetchone()[0])
for r in db.execute(f"SELECT datetime(e.t/1000,'unixepoch'), b.name, round(e.x,1), round(e.y,1), round(e.z,1), json_extract(e.payload,'$.dz') FROM event e JOIN bot b ON b.guid=e.guid WHERE {box} AND e.subsystem='Movement' AND e.feature='z' AND e.type='jump' ORDER BY e.t", (t0,)):
    print("z_jump", *r)
for r in db.execute("SELECT datetime(e.t/1000,'unixepoch'), b.name, e.subsystem||'.'||e.feature||'.'||e.type, substr(e.payload,1,160) FROM event e JOIN bot b ON b.guid=e.guid WHERE e.t >= ? AND e.map=2825 AND e.payload LIKE '%Nalorakk%' AND e.subsystem='Group' AND e.feature='pull' AND e.type IN ('pull','kill') ORDER BY e.t LIMIT 20", (t0,)):
    print("nalorakk", *r)

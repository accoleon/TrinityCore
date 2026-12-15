#!/usr/bin/env python3
"""Per pull: kill time, raid k/s and its ratio to vNkXcCVTYx2p8BZD#1 (3418.1 k/s, 160.2 s), Unholy k/s, deaths.

Usage: pulls.py <bots-events.sqlite> side=ENC,ENC ...
"""
import sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?immutable=1', uri=True)
print('enc  side     encounter  kill_s  raid_k/s  vs_vNkX  unholy_k/s  deaths')
for spec in sys.argv[2:]:
    side, encs = spec.split('=')
    for e in map(int, encs.split(',')):
        o, c, en = db.execute('select opened_ms, ended_ms, encounter_id from encounter where id=?', (e,)).fetchone()
        d = (c - o) / 1000
        raid = db.execute("select sum(amount) from encounter_spell where encounter=? and kind='damage'", (e,)).fetchone()[0] / d / 1000
        uh = [db.execute("select coalesce(sum(amount),0) from encounter_spell where encounter=? and guid=? and kind='damage'", (e, g)).fetchone()[0] / d / 1000
              for (g,) in db.execute('select guid from encounter_player where encounter=? and spec=252', (e,))]
        deaths = db.execute('select count(*) from encounter_death where encounter=?', (e,)).fetchone()[0]
        print(f"{e:3}  {side:7}  {en:9}  {d:6.1f}  {raid:8.1f}  {raid/3418.1:6.2f}  {' '.join(f'{x:.1f}' for x in uh) or '-':10}  {deaths}")

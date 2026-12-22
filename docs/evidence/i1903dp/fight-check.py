#!/usr/bin/env python3
"""What the next fight run's telemetry (bots-events.sqlite) must show for these changes, per spell: heals, criticals, casts.
Run: python3 fight-check.py <bots-events.sqlite>. Exits 1 when a line fails."""
import sqlite3, sys
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
def heals(i):
    return c.execute("select count(*), coalesce(sum(json_extract(payload,'$.crit')),0) from event where feature='heal' and type='done' "
                     "and json_extract(payload,'$.spell')=?", (i,)).fetchone()
casts = c.execute("select count(*) from event where type='cast' and json_extract(payload,'$.spell')=108280").fetchone()[0]
bad = 0
def line(ok, text):
    global bad
    bad += not ok; print('PASS' if ok else 'FAIL', text)
n, k = heals(114942)
line(casts == 0 or n > casts * 10, f'Healing Tide Totem 108280: {casts} casts, {n} heals of 114942')
for i, name in ((379, 'Earth Shield'), (382024, 'Earthliving'), (462384, 'Spouting Spirits'), (462425, 'Tidewaters')):
    n, k = heals(i)
    line(n < 20 or k > 0, f'{name} {i}: {k} critical of {n} heals')
sys.exit(bool(bad))

#!/usr/bin/env python3
"""Cast timeline of one bot in one encounter: rotation casts from the slice's bot event log
(Combat/rotation/cast_verified), with the cast distance, plus a per-window summary of Void Metamorphosis.
usage: timeline.py <bots-events.sqlite> <encounter id> <bot name>"""
import json, sqlite3, sys, collections
NAMES = {473662: 'Consume', 1217610: 'Devour', 473728: 'Void Ray', 1221150: 'Collapsing Star', 1226019: 'Reap',
         1245453: 'Cull', 1245470: "Reaper's Toll", 1245412: 'Voidblade', 1245483: 'Pierce the Veil',
         1246167: 'The Hunt', 1259431: "Predator's Wake", 198793: 'Vengeful Retreat', 1217605: 'Void Metamorphosis',
         1241937: 'Soul Immolation', 258920: 'Immolation Aura', 1239524: 'Eradicate', 1226033: 'Eradicate',
         1225826: 'Eradicate'}
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
enc, name = int(sys.argv[2]), sys.argv[3]
opened, ended = db.execute('select opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone()
guid = db.execute('select guid from bot where name=?', (name,)).fetchone()[0]
rows = db.execute("select t, payload from event where guid=? and subsystem='Combat' and feature='rotation' and type='cast_verified' "
                  "and t between ? and ? order by t", (guid, opened, ended)).fetchall()
counts = collections.Counter()
for t, p in rows:
    p = json.loads(p)
    sid = p.get('spell')
    if sid not in NAMES:
        continue
    counts[NAMES[sid]] += 1
    print('%6.1f %-20s %-22s %s' % ((t - opened) / 1000, NAMES[sid], (p.get('target') or '')[:22], p.get('cast_distance', '')))
print('duration %.1f s' % ((ended - opened) / 1000))
for k, v in counts.most_common():
    print('%-20s %d' % (k, v))

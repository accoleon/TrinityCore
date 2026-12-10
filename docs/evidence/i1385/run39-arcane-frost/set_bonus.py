"""Class set bonus rows (`Combat.metrics.set_bonus`, Bot.Debug.SpellHits) of named bots from a slice's bots-events.sqlite
(read-only): per bot and set spell, the rows, what they did and the summed count, beside the bot's Glacial Spike / Arcane
Missiles casts (the events the bonuses hang on).
usage: python3 -I set_bonus.py <bots-events.sqlite> <bot name> [<bot name> ...]"""
import json, sqlite3, sys

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
for name in sys.argv[2:]:
    (g,) = db.execute('SELECT guid FROM bot WHERE name=?', (name,)).fetchone()
    print(f'{name} (guid {g})')
    rows = db.execute("SELECT payload FROM event WHERE guid=? AND feature='metrics' AND type='set_bonus'", (g,)).fetchall()
    agg = {}
    for (p,) in rows:
        p = json.loads(p)
        k = (p['set_spell'], p['what'])
        a = agg.setdefault(k, [0, 0]); a[0] += 1; a[1] += p['count']
    for (s, w), (n, c) in sorted(agg.items()):
        print(f'  set_bonus {s} {w:24s} rows {n:4d} count {c:5d}')
    casts = db.execute("SELECT json_extract(payload,'$.spell'), count(*) FROM event WHERE guid=? AND feature='rotation' "
                       "AND type IN ('cast_verified','cast_unverified') AND json_extract(payload,'$.spell') IN (199786, 5143, 30451, 1295924) "
                       "GROUP BY 1", (g,)).fetchall()
    print('  casts: ' + ', '.join(f'{s} x{n}' for s, n in casts))

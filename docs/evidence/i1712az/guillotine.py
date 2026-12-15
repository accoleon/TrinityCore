#!/usr/bin/env python3
"""Per wearer of Zul'jin's Guillotine Technique / Maze-roa: Guillotine 1306604, Perfected Guillotine 1306624, Venomfang 1306635,
Venomfang Burst 1306639 - hits/min, k/s, per hit, from a bots-events.sqlite copy.

Usage: guillotine.py SQLITE ENC[,ENC...]
"""
import sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?immutable=1', uri=True)
encs = [int(x) for x in sys.argv[2].split(',')]
SP = {1306604: 'Guillotine', 1306624: 'Perfected Guillotine', 1306635: 'Venomfang', 1306639: 'Venomfang Burst'}
print('enc player spec spell hits hits/min k/s per_hit_k')
for e in encs:
    dur = db.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (e,)).fetchone()[0]
    for g, name, spec in db.execute('select p.guid, p.name, p.spec from encounter_player p where p.encounter=?', (e,)).fetchall():
        for sp, amt, hits in db.execute(f"select spell, amount, hits from encounter_spell where encounter=? and guid=? and kind='damage' and spell in ({','.join(map(str, SP))})", (e, g)):
            print(f'{e} {name} {spec} {sp} {SP[sp]} {hits} {hits*60/dur:.1f} {amt/dur/1000:.1f} {amt/max(hits,1)/1000:.1f}')

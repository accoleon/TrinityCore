#!/usr/bin/env python3
"""Protection warriors per encounter: Shield Slam 23922 casts/min, per hit, crit rate; Devastator 236282 crit rate (the
spec's base crit); Shield Block 132404 and Avatar 107574 uptime, from a bots-events.sqlite copy.

Usage: shield_slam.py SQLITE ENC[,ENC...]
"""
import sqlite3, sys
db = sqlite3.connect(f'file:{sys.argv[1]}?immutable=1', uri=True)
print('enc player ss_hits ss/min ss_per_hit_k ss_crit% devastator_crit% shield_block_up% avatar_up%')
for e in [int(x) for x in sys.argv[2].split(',')]:
    dur = db.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (e,)).fetchone()[0]
    for g, name in db.execute('select guid, name from encounter_player where encounter=? and spec=73', (e,)):
        def sp(s):
            return db.execute("select coalesce(sum(hits),0), coalesce(sum(crits),0), coalesce(sum(amount),0) from encounter_spell where encounter=? and guid=? and kind='damage' and spell=?", (e, g, s)).fetchone()
        def up(s):
            r = db.execute('select max(uptime_ms) from encounter_aura where encounter=? and guid=? and spell=? and source_guid=guid', (e, g, s)).fetchone()[0]
            return 100.0 * (r or 0) / 1000.0 / dur
        h, c, a = sp(23922)
        dh, dc, _ = sp(236282)
        print(f'{e} {name} {h} {h*60/dur:.1f} {a/max(h,1)/1000:.1f} {100*c/max(h,1):.0f} {100*dc/max(dh,1):.0f} {up(132404):.0f} {up(107574):.0f}')

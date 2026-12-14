#!/usr/bin/env python3
"""Symbiotic Blooms 439530 applications (+ re-stacks) per minute and per Wild Growth / Regrowth / Efflorescence heal hit of each
Restoration Druid bot of the given encounters (encounter_aura, encounter_spell), plus Tranquility 157982 hits per 740 cast.
usage: ourblooms.py DB ENC[,ENC...]"""
import sqlite3, sys
con = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
for enc in [int(x) for x in sys.argv[2].split(',')]:
    dur = con.execute('select (ended_ms-opened_ms)/60000.0 from encounter where id=?', (enc,)).fetchone()[0]
    for guid, name in con.execute('select guid, name from encounter_player where encounter=? and spec=105', (enc,)).fetchall():
        a, r = con.execute('select coalesce(sum(applications),0), coalesce(sum(refreshes),0) from encounter_aura where encounter=? and spell=439530 and source_guid=?', (enc, guid)).fetchone()
        hits = dict(con.execute("select spell, sum(hits) from encounter_spell where encounter=? and guid=? and kind='heal' and spell in (48438,8936,81269,157982) group by spell", (enc, guid)).fetchall())
        casts = dict(con.execute("select spell, sum(hits) from encounter_spell where encounter=? and guid=? and kind='cast' and spell in (740,48438,18562) group by spell", (enc, guid)).fetchall())
        n = sum(hits.get(s, 0) for s in (48438, 8936, 81269))
        print(f"enc {enc} {name}: Symbiotic Blooms apply {a} re-stack {r} = {a+r} ({(a+r)/dur:.1f}/min); source heals WG {hits.get(48438,0)} RG {hits.get(8936,0)} Eff {hits.get(81269,0)}"
              f" -> {(a+r)/max(n,1):.4f} per heal; WG casts {casts.get(48438,0)} Swiftmend {casts.get(18562,0)}; Tranquility casts {casts.get(740,0)} 157982 hits {hits.get(157982,0)}")

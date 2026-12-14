#!/usr/bin/env python3
"""Per-ability raw healing (effective + overheal, absorbs as effective), hits and casts per minute of every Restoration Druid
bot of the given encounters, from the slice's bots-events.sqlite (encounter_spell for amounts, encounter_cast when present).
usage: ourabil.py DB ENC[,ENC...] [NAME_RE]"""
import re, sqlite3, sys
db, encs = sys.argv[1], [int(x) for x in sys.argv[2].split(',')]
name_re = re.compile(sys.argv[3]) if len(sys.argv) > 3 else None
con = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
tables = {r[0] for r in con.execute("select name from sqlite_master where type='table'")}
pcols = [r[1] for r in con.execute('pragma table_info(encounter_player)')]
names = {}
for enc in encs:
    dur = con.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (enc,)).fetchone()[0]
    for row in con.execute('select * from encounter_player where encounter=?', (enc,)):
        p = dict(zip(pcols, row))
        if p['spec'] != 105:
            continue
        spec = 'Druid-Restoration'
        if name_re and not name_re.search(p['name']):
            continue
        print(f"enc {enc} {p['name']} {spec} pull {dur:.1f} s")
        print(f"  {'spell':>8s} {'eff k/s':>8s} {'over k/s':>8s} {'raw k/s':>8s} {'oh%':>5s} {'hits':>5s}")
        tot = 0
        for spell, kind, amt, ov, hits in con.execute("select spell, kind, sum(amount), sum(overheal), sum(hits) from encounter_spell where encounter=? and guid=? and kind in ('heal','absorb') group by spell, kind order by sum(amount)+sum(overheal) desc", (enc, p['guid'])):
            raw = amt + (ov or 0); tot += raw
            print(f"  {spell:8d} {amt/dur/1e3:8.2f} {(ov or 0)/dur/1e3:8.2f} {raw/dur/1e3:8.2f} {100*(ov or 0)/max(raw,1):5.0f} {hits:5d} {kind}")
        print(f"  raw total {tot/dur/1e3:.2f} k/s")
        print('  casts/min:', ', '.join(f"{sp} {n} ({n*60/dur:.2f})" for sp, n in con.execute("select spell, sum(hits) from encounter_spell where encounter=? and guid=? and kind='cast' group by spell order by sum(hits) desc", (enc, p['guid']))))

#!/usr/bin/env python3
"""Per Devourer bot and Nek'zali pull: Void Ray channels (473728 casts) and the damage of its two tick spells per channel,
Collapsing Star (1221150 casts, 1221162 damage), The Hunt / Predator's Wake charges (1246167, 1259431 casts) and the
damage of 1246169 + 1246168, beside the reference player Zalam (Qd8PDF6ZC7MtLWXG#22, 192.0 s).
Usage: devourer_abilities.py BOTS_EVENTS_SQLITE"""
import sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
REF = dict(vr_casts=20, vr_dmg=12004000 / 2, cs_casts=8, cs_dmg=12075104 / 2, charges=9, hunt_dmg=5838344, dur=192.0)
def val(enc, guid, spell, kind, col='amount'):
    r = db.execute(f"select coalesce(sum({col}),0) from encounter_spell where encounter=? and guid=? and spell=? and kind=?", (enc, guid, spell, kind)).fetchone()
    return r[0]
print("pull bot        kill_s  vr_casts ref  vr_per_cast    ref  ratio cs_casts/min ref/min cs_per_cast    ref | charges/min ref/min hunt_per_charge ref")
for enc, opened, ended in db.execute("select id, opened_ms, ended_ms from encounter where encounter_id=3470 and result='kill'").fetchall():
    dur = (ended - opened) / 1000
    for guid, name in db.execute("select guid, name from encounter_player where encounter=? and spec=1480", (enc,)).fetchall():
        vr = val(enc, guid, 473728, 'cast', 'hits')
        vrd = val(enc, guid, 1213649, 'damage') + val(enc, guid, 1214595, 'damage')
        cs = val(enc, guid, 1221150, 'cast', 'hits'); csd = val(enc, guid, 1221162, 'damage')
        ch = val(enc, guid, 1246167, 'cast', 'hits') + val(enc, guid, 1259431, 'cast', 'hits')
        hd = val(enc, guid, 1246169, 'damage') + val(enc, guid, 1246168, 'damage')
        rv = REF['vr_dmg'] / REF['vr_casts']
        pc = vrd / vr if vr else 0
        print(f"{enc:>4} {name:<11} {dur:6.1f} {vr:>8} {REF['vr_casts']:>3} {pc:>12.0f} {rv:>6.0f} {pc / rv:5.2f} | "
              f"{cs / dur * 60:>12.2f} {REF['cs_casts'] / REF['dur'] * 60:>7.2f} {csd / cs if cs else 0:>11.0f} {REF['cs_dmg'] / REF['cs_casts']:>6.0f} | "
              f"{ch / dur * 60:>11.2f} {REF['charges'] / REF['dur'] * 60:>7.2f} {hd / ch if ch else 0:>15.0f} {REF['hunt_dmg'] / REF['charges']:.0f}")

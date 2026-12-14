#!/usr/bin/env python3
"""Keeper of the Grove rows of Breltok against the reference player (Yr#1 Resto 1, YrXcwT3CxzbGtPQg#1, fight 156.1 s):
raw (effective + overheal) k/s per ability group, casts per minute, and every healer's raw ratio from the rawheal.py JSON.
usage: keeper.py DB ENC:LABEL [ENC:LABEL ...]   (LABEL = the <copy>-rawheal.json stem in the same directory)"""
import json, os, sqlite3, sys
REF = {  # Warcraft Logs Healing table of actor 14 (ref-abilities.txt of docs/evidence/i1716/rdruid), raw k/s
    'Dream Bloom 434141': ([434141], 4.37),
    'Grove Guardians 102693 (Nourish 422090 + Swiftmend 142421)': ([422090, 142421], 4.49),
    'Sylvan Beckoning 1264618 (Tranquility 1264659 + Regrowth 1264664)': ([1264659, 1264664], 7.68),
    'Tranquility 157982': ([157982], 35.43), 'Wild Growth 48438': ([48438], 28.51), 'Regrowth 8936': ([8936], 23.68),
    'Rejuvenation 774': ([774], 10.08), 'Efflorescence 81269': ([81269], 8.28), 'Swiftmend 18562': ([18562], 8.11),
    'Lifebloom 33763': ([33763], 4.91), 'Everbloom 1244341': ([1244341], 4.00), 'Tranquility 740': ([740], 3.41),
}
REF_CPM = {18562: 1.54, 48438: 3.07, 8936: 5.38, 774: 1.92, 33763: 1.54, 391528: 1.15, 740: 0.38}
db = sys.argv[1]
here = os.path.dirname(os.path.abspath(__file__))
con = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
for arg in sys.argv[2:]:
    enc, label = arg.split(':')
    enc = int(enc)
    dur = con.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (enc,)).fetchone()[0]
    deaths = con.execute('select count(*) from encounter_death where encounter=?', (enc,)).fetchone()[0]
    guid, name = con.execute("select guid, name from encounter_player where encounter=? and name like 'Breltok%'", (enc,)).fetchone()
    raw = {s: (a or 0) + (o or 0) for s, a, o in con.execute(
        "select spell, sum(amount), sum(overheal) from encounter_spell where encounter=? and guid=? and kind in ('heal','absorb') group by spell", (enc, guid))}
    hits = {s: h for s, h in con.execute("select spell, sum(hits) from encounter_spell where encounter=? and guid=? and kind in ('heal','absorb') group by spell", (enc, guid))}
    casts = {s: n for s, n in con.execute("select spell, sum(hits) from encounter_spell where encounter=? and guid=? and kind='cast' group by spell", (enc, guid))}
    print(f"enc {enc} {label} {name} pull {dur:.1f} s, deaths {deaths}")
    print(f"  {'ability':66s} {'ours':>7s} {'ref':>7s} {'ratio':>6s} {'hits':>5s}")
    for k, (ids, ref) in REF.items():
        ours = sum(raw.get(i, 0) for i in ids) / dur / 1e3
        print(f"  {k:66s} {ours:7.2f} {ref:7.2f} {ours/ref:6.2f} {sum(hits.get(i, 0) for i in ids):5d}")
    print('  casts/min ours (ref): ' + ', '.join(f"{s} {casts.get(s, 0)*60/dur:.2f} ({c})" for s, c in REF_CPM.items()))
    rh = json.load(open(os.path.join(here, os.path.dirname(label) or '.', os.path.basename(label) + '-rawheal.json')))
    for n, r in sorted(rh['bots'].items()):
        if 'ref_raw_per_s' in r and any(x in r['ref'] for x in ('Restoration', 'Holy', 'Discipline', 'Mistweaver', 'Preservation')):
            print(f"  healer {n:14s} {r['ref']:26s} raw {r['raw_per_s']/1e3:7.2f} / {r['ref_raw_per_s']/1e3:7.2f} = {r['raw_per_s']/r['ref_raw_per_s']:.2f}"
                  f"   effective {r['eff_per_s']/r['ref_eff_per_s']:.2f}")

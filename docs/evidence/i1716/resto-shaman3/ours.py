#!/usr/bin/env python3
"""Per Restoration Shaman bot of the listed encounters: casts per minute by ability (cast_verified + cast_unverified events), raw/effective healing
per second by spell (encounter_spell heal + absorb rows; totems carry the owner's guid), damage done, and the reference
player's casts per minute beside (refcasts.py output of YrXcwT3CxzbGtPQg#1 actor 10).
usage: ours.py DB ENC[,ENC...] [NAME_LIKE]"""
import sqlite3, sys, json
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
encs = [int(x) for x in sys.argv[2].split(',')]
like = sys.argv[3] if len(sys.argv) > 3 else 'Hahorx%'
REF_S = 156.1
ref_casts = {'188196': 16, '61295': 13, '1064': 9, '5394': 6, '444995': 5, '1267068': 3, '77472': 3, '378081': 1, '192077': 1, '108287': 1}
names = {'188196': 'Lightning Bolt', '51505': 'Lava Burst', '470411': 'Flame Shock', '188443': 'Chain Lightning', '61295': 'Riptide',
         '1064': 'Chain Heal', '5394': 'Healing Stream Totem', '444995': 'Surging Totem', '73920': 'Healing Rain', '1267068': 'Stormstream Totem',
         '77472': 'Healing Wave', '8004': 'Healing Surge', '378081': "Nature's Swiftness", '98008': 'Spirit Link Totem', '108280': 'Healing Tide Totem',
         '114052': 'Ascendance', '73685': 'Unleash Life', '974': 'Earth Shield', '52127': 'Water Shield', '57994': 'Wind Shear', '77130': 'Purify Spirit',
         '2825': 'Bloodlust', '32182': 'Heroism', '382021': 'Earthliving Weapon', '462854': 'Skyfury', '192077': 'Wind Rush Totem', '108287': 'Totemic Projection'}
def norm(s):
    s = str(s)
    return s.split(' (-> ')[1].rstrip(')') if ' (-> ' in s else s
for e in encs:
    o, c = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
    dur = (c - o) / 1000
    for g, n in db.execute("select guid, name from encounter_player where encounter=? and name like ?", (e, like)).fetchall():
        casts = {}
        # a cast that landed: cast_verified (an aura, damage or heal followed) or cast_unverified (a totem, no observable effect)
        for s, k in db.execute("select json_extract(payload,'$.spell'), count(*) from event where guid=? and type in ('cast_verified','cast_unverified') and t between ? and ? group by 1", (g, o, c)):
            casts[norm(s)] = casts.get(norm(s), 0) + k
        print('enc %d %s  %.1f s' % (e, n, dur))
        print('  %-24s %6s %7s | %6s %7s' % ('ability', 'casts', 'per_min', 'ref', 'ref/min'))
        keys = sorted(set(casts) | set(ref_casts), key=lambda k: -(casts.get(k, 0) + ref_casts.get(k, 0)))
        for k in keys:
            print('  %-24s %6d %7.2f | %6d %7.2f' % (names.get(k, k)[:24], casts.get(k, 0), casts.get(k, 0) * 60 / dur, ref_casts.get(k, 0), ref_casts.get(k, 0) * 60 / REF_S))
        print('  %-24s %6d %7.2f | %6d %7.2f' % ('TOTAL', sum(casts.values()), sum(casts.values()) * 60 / dur, sum(ref_casts.values()), sum(ref_casts.values()) * 60 / REF_S))
        tr = te = 0
        print('  %-9s %-26s %8s %8s %5s %6s' % ('spell', 'heal', 'raw_k/s', 'eff_k/s', 'ovh%', 'hits'))
        for sp, kind, a, oh, h in db.execute("select spell, kind, sum(amount), sum(overheal), sum(hits) from encounter_spell where encounter=? and guid=? and kind in ('heal','absorb') group by spell, kind order by sum(amount)+sum(overheal) desc", (e, g)):
            oh = oh or 0; tr += a + oh; te += a
            print('  %-9s %-26s %8.1f %8.1f %5.0f %6d' % (sp, kind, (a + oh) / dur / 1000, a / dur / 1000, 100 * oh / max(1, a + oh), h or 0))
        dmg = db.execute("select sum(amount) from encounter_spell where encounter=? and guid=? and kind='damage'", (e, g)).fetchone()[0] or 0
        print('  TOTAL raw %.1f k/s eff %.1f k/s overheal %.0f%%; damage %.1f k/s' % (tr / dur / 1000, te / dur / 1000, 100 * (1 - te / max(1, tr)), dmg / dur / 1000))

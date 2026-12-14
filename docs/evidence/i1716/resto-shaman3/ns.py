#!/usr/bin/env python3
"""Nature's Swiftness 378081 casts and the spell that consumed each (the bot's next landed cast), Stormstream Totem 1267068
casts, Riptide 61295 casts and distinct targets, Chain Heal 1064 / Healing Wave 77472 casts with Chain Heal hits per cast,
for the Restoration Shaman bots of the listed encounters (rotation cast events; from the pull to the kill).
usage: ns.py DB ENC[,ENC...] [NAME_LIKE]"""
import json, sqlite3, sys
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
like = sys.argv[3] if len(sys.argv) > 3 else 'Hahorx%'
NAMES = {188196: 'Lightning Bolt', 188443: 'Chain Lightning', 1064: 'Chain Heal', 77472: 'Healing Wave', 8004: 'Healing Wave', 61295: 'Riptide'}
for e in [int(x) for x in sys.argv[2].split(',')]:
    o, c = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
    for g, n in db.execute('select guid, name from encounter_player where encounter=? and name like ?', (e, like)).fetchall():
        rows = [(t, json.loads(p)) for t, p in db.execute("select t, payload from event where guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ? order by t", (g, o - 60000, c))]
        def spell(p):
            s = str(p.get('spell')); return int(s.split(' (-> ')[-1].rstrip(')'))
        ns = []
        for i, (t, p) in enumerate(rows):
            if spell(p) == 378081:
                nxt = next(((t2, p2) for t2, p2 in rows[i + 1:] if spell(p2) != 378081), None)
                ns.append('%.1f s -> %s %s (+%.1f s)' % ((t - o) / 1000, NAMES.get(spell(nxt[1]), spell(nxt[1])) if nxt else '-', nxt[1].get('target', '') if nxt else '', (nxt[0] - t) / 1000 if nxt else 0))
        inf = [(t, p) for t, p in rows if t >= o]
        cnt = lambda s: sum(1 for t, p in inf if spell(p) == s)
        rip = [p.get('target') for t, p in inf if spell(p) == 61295]
        chh = db.execute("select count(*) from event where guid=? and feature='heal' and type='done' and json_extract(payload,'$.spell')=1064 and t between ? and ?", (g, o, c)).fetchone()[0]
        print('enc %d %s (%.1f s): Nature\'s Swiftness %d [%s] (60 s before the pull counted); Stormstream Totem %d; Riptide %d casts on %d distinct targets; Chain Heal %d casts (%.1f hits per cast), Healing Wave %d' % (
            e, n, (c - o) / 1000, len(ns), '; '.join(ns), cnt(1267068), len(rip), len(set(rip)), cnt(1064), chh / max(1, cnt(1064)), cnt(77472) + cnt(8004)))
print("reference YrXcwT3CxzbGtPQg#1 (156.1 s, ref-ns-riptide-events.txt): Nature's Swiftness 1 [128.0 s -> Healing Wave 128.6 s]; Stormstream Totem 3 (grants 48.0 Riptide, 85.0 Riptide, 128.6 the Nature's Swiftness Healing Wave); Riptide 13 casts on 10 named targets of 13 (Paladin-Retribution#8 x3, #22 x2, Priest-Holy#6 x2); Chain Heal 9 (5.3 hits per cast, all Lively Totems), Healing Wave 3")

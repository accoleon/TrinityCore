#!/usr/bin/env python3
"""Per spec AoE/cleave spells: casts/min, damage hits per cast, k/s per player, pooled over a side's pulls.

Usage: aoe.py <bots-events.sqlite> side=enc,enc ...
"""
import sqlite3, sys, collections
# spec -> [(label, cast spell, damage spell)]
AOE = {
    70:  [('Divine Storm', 53385, 224239)],
    71:  [('Sweeping Strikes', 260708, None), ('Cleave', 845, 845), ('Whirlwind', 1680, 199658), ('Bladestorm', 227847, 50622)],
    73:  [('Thunder Clap', 6343, 6343), ('Revenge', 6572, 6572)],
    103: [('Swipe', 106785, 106785), ('Primal Wrath', 285381, 285381), ('Rip', 1079, 1079)],
    104: [('Thrash', 77758, 192090), ('Swipe', 213764, 213771)],
    262: [('Chain Lightning', 188443, 188443), ('Lightning Bolt', 188196, 188196), ('Earthquake', 61882, 77478), ('Earth Shock', 8042, 8042), ('Elemental Blast', 117014, 117014)],
    263: [('Chain Lightning', 188443, 188443), ('Lightning Bolt', 188196, 188196), ('Sundering', 197214, 197214), ('Crash Lightning', 187874, 187874), ('Doom Winds', 384352, None)],
    264: [('Chain Lightning', 188443, 188443), ('Lightning Bolt', 188196, 188196)],
    102: [('Starfall', 191034, 191037), ('Starsurge', 78674, 78674), ('Starfire', 194153, 194153)],
    252: [('Epidemic', 207317, 212739), ('Death Coil', 47541, 47632), ('Death and Decay', 43265, 52212), ('Soul Reaper', 343294, 343294)],
    253: [('1264359', 1264359, None)],
    62:  [('Arcane Explosion', 1449, 1449)],
    64:  [('Blizzard', 190356, 190357)],
    266: [('Implosion', 196277, 196278)],
    270: [('Spinning Crane Kick', 101546, 107270)],
}
f = sys.argv[1]
db = sqlite3.connect(f'file:{f}?immutable=1', uri=True)
sides = [(s.split('=')[0], [int(x) for x in s.split('=')[1].split(',')]) for s in sys.argv[2:]]
print('per player pooled: casts/min | damage hits per cast | damage k/s   (spec total k/s per player)')
for spec, spells in AOE.items():
    for side, encs in sides:
        ptime = 0.0; npl = 0; tot = 0
        agg = collections.defaultdict(lambda: [0, 0])
        for e in encs:
            dur = db.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (e,)).fetchone()[0]
            for (g,) in db.execute('select guid from encounter_player where encounter=? and spec=?', (e, spec)):
                npl += 1; ptime += dur
                for sp, kind, amt, hits in db.execute("select spell,kind,amount,hits from encounter_spell where encounter=? and guid=? and kind in ('damage','cast')", (e, g)):
                    agg[(sp, kind)][0] += amt; agg[(sp, kind)][1] += hits
                    if kind == 'damage':
                        tot += amt
        if not npl:
            continue
        parts = []
        for label, cid, did in spells:
            casts = agg[(cid, 'cast')][1]
            dh = agg[(did, 'damage')][1] if did else 0
            da = agg[(did, 'damage')][0] if did else 0
            parts.append(f"{label} {casts*60/ptime:5.1f}/min {dh/casts if casts else 0:4.2f}h/c {da/ptime/1000:6.1f}k")
        print(f"{spec:4} {side:8} n={npl:2} total {tot/ptime/1000:6.1f}k/s | " + ' | '.join(parts))

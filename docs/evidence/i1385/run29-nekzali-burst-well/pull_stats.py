"""Per-pull Nek'zali numbers from a slice's bots-events.sqlite (read-only), run 29.

Run: python3 -I pull_stats.py <bots-events.sqlite> <encounter id> [<encounter id> ...]
Well centre (204.9, 0.1). Well hits: Soulcoil Well 1290390 taken (with the spell each hit member cast in the 3 s before).
Latent Cultist burst 1292899: each Essence Rend 1287434 end (carried_end) is a removal; a burst hit 4.6-6.6 s after a
removal of the same member is the bearer's own, any other a hit on another member. Deaths by spell. Walk-out spots.
"""
import collections, json, sqlite3, statistics, sys

WX, WY = 204.9, 0.1


def yd(x, y):
    return ((x - WX) ** 2 + (y - WY) ** 2) ** 0.5


def main(path, ids):
    db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
    names = dict(db.execute('SELECT guid, name FROM bot'))
    for enc in ids:
        t0, t1, result, inst = db.execute('SELECT opened_ms, ended_ms, result, instance_id FROM encounter WHERE id=?', (enc,)).fetchone()
        guids = {g for (g,) in db.execute('SELECT guid FROM encounter_player WHERE encounter=?', (enc,))}
        ev = lambda feat, typ: [r for r in db.execute(
            'SELECT guid, t, x, y, payload FROM event WHERE feature=? AND type=? AND t BETWEEN ? AND ? ORDER BY t',
            (feat, typ, t0, t1 + 7000)).fetchall() if r[0] in guids]
        taken = ev('damage', 'taken')
        spell = lambda r: json.loads(r[4]).get('spell')
        well = [r for r in taken if spell(r) == 1290390 and r[1] <= t1]
        burst = [r for r in taken if spell(r) == 1292899]
        ends = [(g, t) for g, t, x, y, p in ev('avoid', 'hazard')
                if json.loads(p).get('what') == 'carried_end' and json.loads(p).get('spell_id') == 1287434 and t <= t1]
        own = [r for r in burst if any(g == r[0] and 4600 <= r[1] - t <= 6600 for g, t in ends)]
        deaths = db.execute('SELECT spell, count(*) FROM encounter_death WHERE encounter=? GROUP BY 1 ORDER BY 2 DESC', (enc,)).fetchall()
        print(f'encounter {enc}: instance {inst}, {result}, {(t1 - t0) / 1000:.1f} s')
        print(f'  Soulcoil Well 1290390 hits: {len(well)} on {len({r[0] for r in well})} members')
        casts = [r for r in db.execute("SELECT guid, t, payload FROM event WHERE feature='rotation' AND type IN ('cast_verified','cast_unverified') "
                                       "AND t BETWEEN ? AND ?", (t0 - 5000, t1)).fetchall() if r[0] in guids]
        for g, t, x, y, p in well:
            before = [json.loads(c[2]).get('spell') for c in casts if c[0] == g and 0 <= t - c[1] <= 3000]
            print(f'    t={(t - t0) / 1000:6.1f} {names.get(g)} at {yd(x, y):.1f} yd; casts in the 3 s before: {before}')
        print(f'  Essence Rend removals: {len(ends)}; Latent Cultist burst 1292899 hits: {len(burst)} '
              f'(bearer itself {len(own)}, other members {len(burst) - len(own)})')
        print('  deaths by spell: ' + ', '.join(f'{s}:{n}' for s, n in deaths))
        for g, t, x, y, p in ev('encounter', 'walk_out'):
            d = json.loads(p)
            if d.get('result') == 'spot':
                print(f'  {names.get(g)} t={(t - t0) / 1000:.1f} s walk_out spot ({d["spot_x"]:.1f}, {d["spot_y"]:.1f}): {yd(d["spot_x"], d["spot_y"]):.1f} yd from the well, '
                      f'west of it {d["spot_x"] < WX}')
        refused = collections.Counter((names.get(g), json.loads(p).get('spell')) for g, t, x, y, p in ev('rotation', 'cast')
                                      if json.loads(p).get('gate') == 'lands_in_no_go')
        if refused:
            print('  leaps refused (lands_in_no_go): ' + ', '.join(f'{n} {s} x{c}' for (n, s), c in refused.items()))


if __name__ == '__main__':
    main(sys.argv[1], [int(a) for a in sys.argv[2:]])

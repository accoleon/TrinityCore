"""Per-pull Nek'zali numbers from a slice's bots-events.sqlite (read-only), run 30.

Run: python3 -I pull_stats.py <bots-events.sqlite> <encounter id> [<encounter id> ...]
Well centre (204.9, 0.1). Soulcoil Well 1290390 hits taken, in the 0-60 / 60-300 / 300+ s bands, with the hit member's
role and distance from the centre. Latent Cultist burst 1292899: each Essence Rend 1287434 end (carried_end) is a
removal; a burst hit 4.6-6.6 s after a removal of the same member is the bearer's own, any other a hit on another member.
Latent Cultist area 1288554 deaths with the member's last event position. carried_no_spot count. Deaths by spell.
Pending burst hazards seen (an avoid/hazard row naming spell 1292899).
"""
import collections, json, sqlite3, sys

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
        bands = collections.Counter('0-60' if r[1] - t0 < 60000 else ('60-300' if r[1] - t0 < 300000 else '300+') for r in well)
        burst = [r for r in taken if spell(r) == 1292899]
        hazard_rows = ev('avoid', 'hazard')
        ends = [(g, t) for g, t, x, y, p in hazard_rows
                if json.loads(p).get('what') == 'carried_end' and json.loads(p).get('spell_id') == 1287434 and t <= t1]
        no_spot = [r for r in hazard_rows if json.loads(r[4]).get('what') == 'carried_no_spot']
        burst_escapes = [r for r in hazard_rows if json.loads(r[4]).get('spell_id') == 1292899 and json.loads(r[4]).get('what') == 'ground']
        own = [r for r in burst if any(g == r[0] and 4600 <= r[1] - t <= 6600 for g, t in ends)]
        deaths = db.execute('SELECT spell, count(*) FROM encounter_death WHERE encounter=? GROUP BY 1 ORDER BY 2 DESC', (enc,)).fetchall()
        area_deaths = db.execute('SELECT guid, t_ms FROM encounter_death WHERE encounter=? AND spell=1288554 ORDER BY t_ms', (enc,)).fetchall()
        print(f'encounter {enc}: instance {inst}, {result}, {(t1 - t0) / 1000:.1f} s')
        print(f'  Soulcoil Well 1290390 hits: {len(well)} on {len({r[0] for r in well})} members; '
              f'bands 0-60 s {bands["0-60"]}, 60-300 s {bands["60-300"]}, 300+ s {bands["300+"]}')
        for g, t, x, y, p in well:
            print(f'    t={(t - t0) / 1000:6.1f} {names.get(g)} at {yd(x, y):.1f} yd ({x:.1f}, {y:.1f})')
        print(f'  Essence Rend removals: {len(ends)}; Latent Cultist burst 1292899 hits: {len(burst)} '
              f'(bearer itself {len(own)}, other members {len(burst) - len(own)}); burst-spot escapes (avoid ground 1292899): {len(burst_escapes)}')
        for g, t, x, y, p in burst:
            print(f'    burst t={(t - t0) / 1000:6.1f} {names.get(g)} at ({x:.1f}, {y:.1f}) {"own" if (g, t, x, y, p) in own else "other"}')
        print(f'  Latent Cultist area 1288554 deaths: {len(area_deaths)}')
        for g, t in area_deaths:
            pos = db.execute('SELECT x, y FROM event WHERE guid=? AND t<=? AND x IS NOT NULL ORDER BY t DESC LIMIT 1', (g, t)).fetchone()
            print(f'    t={(t - t0) / 1000:6.1f} {names.get(g)} at ({pos[0]:.1f}, {pos[1]:.1f}), {yd(*pos):.1f} yd from the well' if pos else
                  f'    t={(t - t0) / 1000:6.1f} {names.get(g)}')
        print(f'  carried_no_spot: {len(no_spot)}')
        print('  deaths by spell: ' + ', '.join(f'{s}:{n}' for s, n in deaths))


if __name__ == '__main__':
    main(sys.argv[1], [int(a) for a in sys.argv[2:]])

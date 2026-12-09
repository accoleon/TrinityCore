"""Per-pull Nek'zali positioning numbers from a slice's bots-events.sqlite (read-only).

Run: python3 -I pull_stats.py <bots-events.sqlite> <encounter id> [<encounter id> ...]
Well centre: Nek'zali's home (205.82, -0.18). Well hits: Soulcoil Well 1290390 taken. Latent Cultist burst 1292899
hits split into the bearer's own (its Essence Rend 1287434 ends within 1 s of the hit, carried_end) and other members.
"""
import json, sqlite3, statistics, sys

WX, WY = 205.82, -0.18


def yd(x, y):
    return ((x - WX) ** 2 + (y - WY) ** 2) ** 0.5


def main(path, ids):
    db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
    names = dict(db.execute('SELECT guid, name FROM bot'))
    for enc in ids:
        row = db.execute('SELECT opened_ms, ended_ms, result, instance_id FROM encounter WHERE id=?', (enc,)).fetchone()
        t0, t1, result, inst = row
        ev = lambda feat, typ: db.execute(
            'SELECT guid, t, x, y, payload FROM event WHERE feature=? AND type=? AND t BETWEEN ? AND ? ORDER BY t',
            (feat, typ, t0, t1)).fetchall()
        guids = {g for (g,) in db.execute('SELECT DISTINCT guid FROM encounter_spell WHERE encounter=?', (enc,))}
        taken = [r for r in ev('damage', 'taken') if r[0] in guids]
        well = [r for r in taken if json.loads(r[4]).get('spell') == 1290390]
        burst = [r for r in taken if json.loads(r[4]).get('spell') == 1292899]
        ends = [(g, t) for g, t, x, y, p in ev('avoid', 'hazard') if g in guids
                and json.loads(p).get('what') == 'carried_end' and json.loads(p).get('spell_id') == 1287434]
        own = [r for r in burst if any(g == r[0] and abs(t - r[1]) <= 1500 for g, t in ends)]
        deaths = db.execute('SELECT spell, count(*) FROM encounter_death WHERE encounter=? GROUP BY 1 ORDER BY 2 DESC', (enc,)).fetchall()
        print(f'encounter {enc}: instance {inst}, {result}, {(t1 - t0) / 1000:.1f} s')
        print(f'  Soulcoil Well 1290390 hits: {len(well)} on {len({r[0] for r in well})} members; well deaths: '
              f'{sum(n for s, n in deaths if s == 1290390)}')
        print(f'  Latent Cultist burst 1292899 hits: {len(burst)} (bearer itself {len(own)}, other members {len(burst) - len(own)})')
        print('  deaths by spell: ' + ', '.join(f'{s}:{n}' for s, n in deaths))
        # Distance from the well centre by role, from the 5 s stand samples.
        samples = {}
        boss = []
        for g, t, x, y, p in ev('encounter', 'stand_sample'):
            if g not in guids:
                continue
            d = json.loads(p)
            samples.setdefault(d['role'], []).append(d['no_go_yd'])
            if d.get('boss_on_me'):
                boss.append(((t - t0) / 1000, d['no_go_yd'], d['boss_no_go_yd']))
        for role, values in sorted(samples.items()):
            print(f'  {role}: median {statistics.median(values):.1f} yd from the well centre (n={len(values)})')
        if boss:
            print('  boss tank (t s, tank yd, boss yd): ' + ' '.join(f'({t:.0f},{a:.1f},{b:.1f})' for t, a, b in boss[:40]))
            in_window = [b for t, a, b in boss if 30 <= t <= 60]
            if in_window:
                print(f'  boss yd from the centre at 30-60 s: median {statistics.median(in_window):.1f}')
        for g, t, x, y, p in ev('encounter', 'walk_out_landed') + ev('encounter', 'walk_out'):
            if g in guids:
                d = json.loads(p)
                print(f'  {names.get(g)} t={(t - t0) / 1000:.1f} s walk_out {d.get("result", "landed")}: nearest member {d.get("nearest_member_yd", -1):.1f} yd'
                      + (f', from the raid centre {d["centre_yd"]:.1f} yd' if 'centre_yd' in d else ''))
        drops = [json.loads(p)['no_go_yd'] for g, t, x, y, p in ev('avoid', 'hazard') if g in guids
                 and json.loads(p).get('what') == 'carried_end' and json.loads(p).get('spell_id') == 1287434]
        if drops:
            print(f'  Essence Rend ends: {len(drops)}, median {statistics.median(drops):.1f} yd from the well, >= 30 yd: {sum(d >= 30 for d in drops)}')


if __name__ == '__main__':
    main(sys.argv[1], [int(a) for a in sys.argv[2:]])

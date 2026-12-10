"""Dummy window of named bots from a slice's bots-events.sqlite (read-only), the bot's summons included: DPS over the window,
damage share, hits, crits and casts by spell (a summon's spell is listed as `pet <entry> <spell>`), refusals and not_cast gates.
usage: python3 -I dummy_window.py <bots-events.sqlite> <since epoch ms> <window s> <bot name> [<bot name> ...]
The window starts at the bot's first dummy hit at or after <since>."""
import collections, json, sqlite3, sys

DUMMIES = ("Raider's Training Dummy", 'Training Dummy')
path, since, win = sys.argv[1], int(sys.argv[2]), float(sys.argv[3])
db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
for name in sys.argv[4:]:
    (g,) = db.execute('SELECT guid FROM bot WHERE name=?', (name,)).fetchone()
    rows = db.execute("SELECT t, feature, type, payload FROM event WHERE guid=? AND t>=? ORDER BY t", (g, since)).fetchall()
    hits = [(t, json.loads(p)) for t, f, ty, p in rows if f == 'metrics' and ty == 'spellhit']
    hits = [(t, p) for t, p in hits if p.get('victim') in DUMMIES and p.get('kind') != 'heal']
    if not hits:
        print(f'{name}: no dummy hits'); continue
    t0 = hits[0][0]; t1 = t0 + int(win * 1000)
    hits = [(t, p) for t, p in hits if t < t1]
    span = [(t, f, ty, json.loads(p)) for t, f, ty, p in rows if t0 <= t < t1]
    total = sum(p['amount'] for t, p in hits)
    by = collections.defaultdict(lambda: [0, 0, 0])
    for t, p in hits:
        key = str(p['spell']) if not p.get('caster_entry') else f"pet {p['caster_entry']} {p['spell']}"
        b = by[key]; b[0] += p['amount']; b[1] += 1; b[2] += 1 if p.get('crit') else 0
    own = sum(a for k, (a, n, c) in by.items() if not k.startswith('pet'))
    casts = collections.Counter(str(p.get('spell')) for t, f, ty, p in span if f == 'rotation' and ty in ('cast_verified', 'cast_unverified'))
    refused = collections.Counter((p.get('spell'), p.get('result')) for t, f, ty, p in span if f == 'rotation' and ty == 'cast_refused')
    gates = collections.Counter((p.get('spell'), p.get('gate')) for t, f, ty, p in span if f == 'rotation' and ty == 'cast' and p.get('what') == 'not_cast')
    print(f'{name} (guid {g}): {total / win:.0f} dps over {win:.0f} s from the first dummy hit (own {own / win:.0f}, summons {(total - own) / win:.0f}); '
          f'{sum(casts.values())} casts, {sum(casts.values()) / win * 60:.1f}/min')
    print(f'  {"spell":>18} {"damage":>11} {"share%":>6} {"hits":>5} {"crit%":>5} {"casts":>5}')
    for s, (a, n, c) in sorted(by.items(), key=lambda kv: -kv[1][0]):
        print(f'  {s:>18} {a:>11} {100 * a / total:6.1f} {n:>5} {100 * c / n:5.0f} {casts.get(s, 0):>5}')
    other = {s: n for s, n in casts.items() if s not in by}
    print('  casts without own damage: ' + ', '.join(f'{s}x{n}' for s, n in sorted(other.items(), key=lambda kv: -kv[1])))
    print('  refused: ' + ', '.join(f'{s} {r} x{n}' for (s, r), n in refused.most_common(8)))
    print('  not_cast gates: ' + ', '.join(f'{s} {r} x{n}' for (s, r), n in gates.most_common(8)))
    print()

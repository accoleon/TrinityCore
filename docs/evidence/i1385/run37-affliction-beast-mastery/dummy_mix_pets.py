"""Dummy window of named bots from a slice's bots-events.sqlite (read-only), pets and summons included: DPS over the
window from the first dummy hit, damage share by (caster, spell) where a pet's or summon's hits carry its creature
entry, the pet total, hits, crits, mean hit, the owner's casts per minute by spell, and the refusals and gates.
usage: python3 -I dummy_mix_pets.py <bots-events.sqlite> <since epoch ms> <window s> <bot name> [<bot name> ...]"""
import collections, json, sqlite3, sys

path, since, win = sys.argv[1], int(sys.argv[2]), float(sys.argv[3])
db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
for name in sys.argv[4:]:
    (g,) = db.execute('SELECT guid FROM bot WHERE name=?', (name,)).fetchone()
    rows = db.execute("SELECT t, feature, type, payload FROM event WHERE guid=? AND t>=? ORDER BY t", (g, since)).fetchall()
    hits = [(t, json.loads(p)) for t, f, ty, p in rows if f == 'metrics' and ty == 'spellhit']
    hits = [(t, p) for t, p in hits if p.get('victim') == "Raider's Training Dummy" and p.get('kind') != 'heal']
    if not hits:
        print(f'{name}: no dummy hits'); continue
    t0 = hits[0][0]; t1 = t0 + int(win * 1000)
    hits = [(t, p) for t, p in hits if t < t1]
    total = sum(p['amount'] for t, p in hits) or 1
    by = collections.defaultdict(lambda: [0, 0, 0, ''])
    pets = collections.Counter()
    for t, p in hits:
        entry = p.get('caster_entry', 0)
        b = by[(entry, p['spell'])]; b[0] += p['amount']; b[1] += 1; b[2] += 1 if p.get('crit') else 0; b[3] = p.get('caster', '')
        if entry:
            pets[(entry, p.get('caster', ''))] += p['amount']
    window = [(t, f, ty, json.loads(p)) for t, f, ty, p in rows if t0 <= t < t1]
    casts = collections.Counter(p.get('spell') for t, f, ty, p in window
                                if f == 'rotation' and ty in ('cast_verified', 'cast_unverified'))
    refused = collections.Counter((p.get('spell'), p.get('reason') or p.get('result')) for t, f, ty, p in window
                                  if f == 'rotation' and ty == 'cast_refused')
    ncast = sum(casts.values())
    print(f'{name} (guid {g}): {total / win:.0f} dps over {win:.0f} s from the first dummy hit; {ncast} casts, {ncast / win * 60:.1f}/min')
    print(f'  {"entry":>7} {"caster":<12} {"spell":>8} {"damage":>11} {"share%":>6} {"hits":>5} {"crits":>5} {"mean":>8} {"casts/min":>9}')
    for (entry, s), (a, n, c, who) in sorted(by.items(), key=lambda kv: -kv[1][0]):
        cpm = f'{casts.get(s, 0) / win * 60:.2f}' if entry == 0 else ''
        print(f'  {entry:>7} {who[:12]:<12} {s:>8} {a:>11} {100 * a / total:6.1f} {n:>5} {c:>5} {a / n:8.0f} {cpm:>9}')
    if pets:
        print('  pets and summons (all their hits): ' + ', '.join(f'{who} {e} {100 * a / total:.1f}%' for (e, who), a in pets.most_common()))
    own = {s for (e, s) in by if e == 0}
    print('  casts without own damage: ' + ', '.join(f'{s}x{n}' for s, n in casts.most_common() if s not in own))
    print('  refused: ' + ', '.join(f'{s}:{r}x{n}' for (s, r), n in refused.most_common(12)))
    print()

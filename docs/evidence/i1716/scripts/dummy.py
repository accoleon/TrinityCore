#!/usr/bin/env python3
"""Dummy window of named bots from a slice's bots-events.sqlite (read-only): damage on the Raider's Training Dummy over the
window from each bot's first dummy hit after SINCE, split by caster (the bot, its pets and guardians) and spell, with white
swings (Combat.damage.white, the pets' Combat.damage.pet_white) as spell 0/75; casts per spell (cast_verified + cast_unverified), active time (seconds with a
cast or a hit), refusals and not_cast gates.
usage: python3 -I dummy.py <bots-events.sqlite> <since epoch ms> <window s> <bot name> [<bot name> ...]"""
import collections, json, sqlite3, sys

path, since, win = sys.argv[1], int(sys.argv[2]), float(sys.argv[3])
db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
DUMMY = 31146
for name in sys.argv[4:]:
    (g,) = db.execute('SELECT guid FROM bot WHERE name=?', (name,)).fetchone()
    rows = [(t, f, ty, json.loads(p)) for t, f, ty, p in db.execute(
        "SELECT t, feature, type, payload FROM event WHERE guid=? AND t>=? ORDER BY t", (g, since))]
    hits = []
    for t, f, ty, p in rows:
        if f == 'metrics' and ty == 'spellhit' and p.get('kind') in ('dmg', 'periodic') and p.get('victim') == "Raider's Training Dummy" \
                and p.get('caster_guid') != 0 and p.get('caster') != p.get('victim'):
            hits.append((t, p.get('caster'), p['spell'], p['amount'], bool(p.get('crit'))))
        elif f == 'damage' and ty == 'pet_white' and p.get('target_entry') == DUMMY:
            hits.append((t, p.get('caster'), 0, p['original'] - p.get('absorbed', 0), p.get('outcome') == 'crit'))
        elif f == 'damage' and ty == 'white' and p.get('target_entry') == DUMMY:
            hits.append((t, name, p.get('spell', 0) or 0, p['original'] - p.get('absorbed', 0), p.get('outcome') == 'crit'))
    if not hits:
        print(f'{name}: no dummy hits\n'); continue
    t0 = hits[0][0]; t1 = t0 + int(win * 1000)
    hits = [h for h in hits if h[0] < t1]
    span = [r for r in rows if t0 <= r[0] < t1]
    total = sum(h[3] for h in hits)
    by = collections.defaultdict(lambda: [0, 0, 0])
    who = collections.Counter()
    for t, c, s, a, cr in hits:
        b = by[(c, s)]; b[0] += a; b[1] += 1; b[2] += cr
        who[c if c == name else 'pets/guardians'] += a
    casts = collections.Counter(int(p.get('spell')) for t, f, ty, p in span if f == 'rotation' and ty in ('cast_verified', 'cast_unverified'))
    refused = collections.Counter((p.get('spell'), p.get('result')) for t, f, ty, p in span if f == 'rotation' and ty == 'cast_refused')
    gates = collections.Counter((p.get('spell'), p.get('gate')) for t, f, ty, p in span if f == 'rotation' and ty == 'cast' and p.get('what') == 'not_cast')
    active = {int((t - t0) / 1000) for t, f, ty, p in span if f == 'rotation' and ty in ('cast_verified', 'cast_unverified')}
    active |= {int((h[0] - t0) / 1000) for h in hits if h[1] == name}
    nc = sum(casts.values())
    print(f'{name} (guid {g}): {total / win:.0f} dps over {win:.0f} s from the first dummy hit; {nc} casts, {nc / win * 60:.1f}/min; '
          f'pets/guardians {100 * who["pets/guardians"] / total:.1f}%; seconds with an own cast or hit {100 * len(active) / win:.0f}%')
    print(f'  {"caster":<16} {"spell":>8} {"damage":>11} {"share%":>6} {"hits":>5} {"crit%":>5} {"casts":>5} {"cpm":>5}')
    for (c, s), (a, n, cr) in sorted(by.items(), key=lambda kv: -kv[1][0]):
        cc = casts.get(s, 0) if c == name else 0
        print(f'  {c[:16]:<16} {s:>8} {a:>11} {100 * a / total:6.1f} {n:>5} {100 * cr / n:5.0f} {cc:>5} {cc / win * 60:5.1f}')
    other = {s: n for s, n in casts.items() if (name, s) not in by}
    print('  casts without own damage: ' + ', '.join(f'{s}x{n}' for s, n in sorted(other.items(), key=lambda kv: -kv[1])))
    print('  refused: ' + ', '.join(f'{s} {r} x{n}' for (s, r), n in refused.most_common(8)))
    print('  not_cast gates: ' + ', '.join(f'{s} {r} x{n}' for (s, r), n in gates.most_common(8)))
    print()

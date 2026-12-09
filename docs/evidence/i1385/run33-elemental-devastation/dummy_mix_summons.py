"""Dummy window of named bots from a slice's bots-events.sqlite (read-only), counting the bot's summons too: DPS over the
window, damage share by spell (a summon's hits are listed per spell and summed under the summon's Warcraft Logs line:
Ancestor 221177 -> 445624 Call of the Ancestors, Storm Elemental 77942/77936 -> 157319, Fire Elemental 61029/95061 ->
118291), hits, crits, mean damage per hit, and the mean hit over the owner's spell power (the bot's own hits' `sp`).
usage: python3 -I dummy_mix_summons.py <bots-events.sqlite> <since epoch ms> <window s> <bot name> [<bot name> ...]"""
import collections, json, sqlite3, statistics, sys

SUMMON_LINE = {221177: (445624, 'Call of the Ancestors'), 77942: (157319, 'Primal Storm Elemental'),
               77936: (157319, 'Primal Storm Elemental'), 61029: (118291, 'Primal Fire Elemental'),
               95061: (118291, 'Primal Fire Elemental')}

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
    own_sp = [p['sp'] for t, p in hits if p.get('caster_entry', 0) == 0 and p.get('sp')]
    sp = statistics.median(own_sp) if own_sp else 0
    total = sum(p['amount'] for t, p in hits)
    by = collections.defaultdict(lambda: [0, 0, 0])
    line = collections.Counter()
    for t, p in hits:
        key = (p.get('caster_entry', 0), p['spell'])
        b = by[key]; b[0] += p['amount']; b[1] += 1; b[2] += 1 if p.get('crit') else 0
        entry = p.get('caster_entry', 0)
        line[SUMMON_LINE[entry] if entry in SUMMON_LINE else (p['spell'], '')] += p['amount']
    casts = collections.Counter(str(p.get('spell')) for t, f, ty, p in
                                ((t, f, ty, json.loads(p)) for t, f, ty, p in rows if t0 <= t < t1)
                                if f == 'rotation' and ty in ('cast_verified', 'cast_unverified'))
    print(f'{name} (guid {g}): {total / win:.0f} dps over {win:.0f} s from the first dummy hit; owner spell power {sp:.0f}')
    print(f'  {"caster":>7} {"spell":>8} {"damage":>11} {"share%":>6} {"hits":>5} {"crits":>5} {"mean":>8} {"mean/sp":>7} {"casts":>5}')
    for (entry, s), (a, n, c) in sorted(by.items(), key=lambda kv: -kv[1][0]):
        print(f'  {entry:>7} {s:>8} {a:>11} {100 * a / total:6.1f} {n:>5} {c:>5} {a / n:8.0f} {a / n / sp if sp else 0:7.2f} {casts.get(str(s), 0) if entry == 0 else "":>5}')
    print('  Warcraft Logs lines (summons summed under their summon spell):')
    for (s, label), a in sorted(line.items(), key=lambda kv: -kv[1]):
        print(f'    {s:>8} {label:<24} {100 * a / total:6.1f}')
    print()

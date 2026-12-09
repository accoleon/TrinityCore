"""Clearcasting gains of a bot over its dummy window, from a slice's bots-events.sqlite (read-only): the
`Combat.metrics.clearcasting_gain` rows by source (after the change), else the base-roll procs (`clearcasting_roll`,
procced) plus the Arcane Surge and Touch of the Magi casts that grant it (before); Arcane Missiles casts per minute.
usage: python3 -I cc_mix.py <bots-events.sqlite> <since epoch ms> <window s> <bot name> [<max stacks>]"""
import collections, json, sqlite3, sys

path, since, win, name = sys.argv[1], int(sys.argv[2]), float(sys.argv[3]), sys.argv[4]
cap = int(sys.argv[5]) if len(sys.argv) > 5 else 3
db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
(g,) = db.execute('SELECT guid FROM bot WHERE name=?', (name,)).fetchone()
rows = [(t, f, ty, json.loads(p)) for t, f, ty, p in
        db.execute("SELECT t, feature, type, payload FROM event WHERE guid=? AND t>=? ORDER BY t", (g, since))]
hits = [t for t, f, ty, p in rows if f == 'metrics' and ty == 'spellhit' and p.get('victim') == "Raider's Training Dummy"]
t0 = hits[0]; t1 = t0 + int(win * 1000); mins = win / 60
span = [(t, f, ty, p) for t, f, ty, p in rows if t0 <= t < t1]
casts = collections.Counter(str(p.get('spell')) for t, f, ty, p in span if f == 'rotation' and ty in ('cast_verified', 'cast_unverified'))
gains = [p for t, f, ty, p in span if f == 'metrics' and ty == 'clearcasting_gain']
src = collections.Counter(); new = collections.Counter()
if gains:
    for p in gains:
        src[p['source']] += 1
        if p.get('stacks_before', 0) < cap:
            new[p['source']] += 1
else:
    for t, f, ty, p in span:
        if f == 'metrics' and ty == 'clearcasting_roll' and p.get('procced'):
            k = {44425: 'base_arcane_barrage', 30451: 'base_arcane_blast', 5143: 'base_arcane_missiles'}.get(p['spell'], 'base_other')
            src[k] += 1
    src['arcane_surge'] += casts.get('365350', 0); src['aegwynns_technique'] += casts.get('321507', 0)
print(f'{name}: Clearcasting gains over {win:.0f} s from the first dummy hit ({"clearcasting_gain rows" if gains else "base rolls + Surge/Touch casts"})')
print(f'  total {sum(src.values()) / mins:.1f}/min' + (f', new stacks (below {cap}) {sum(new.values()) / mins:.1f}/min' if gains else ''))
for k, v in src.most_common():
    print(f'  {k:24s} {v / mins:6.2f}/min' + (f'   new {new[k] / mins:6.2f}/min' if gains else ''))
print(f'  Arcane Missiles casts {casts.get("5143", 0) / mins:.1f}/min, Arcane Barrage {casts.get("44425", 0) / mins:.1f}/min, '
      f'Arcane Blast {casts.get("30451", 0) / mins:.1f}/min, Prismatic Bolt {casts.get("1295924", 0) / mins:.1f}/min')

#!/usr/bin/env python3
"""Per-volley Poison Spear Volley (1246986) tally from a bot events sqlite: volleys.py <file> [--since-ms T].

A volley is one Combat.avoid.hazard what=spot_snapshot row (patched build) or, for a baseline file without them, a
cluster of 1247030 Combat.damage.taken rows from one rider (gap > 3 s starts a new volley). For each volley: the
staged bots' 1247030 hits (outcome normal) and kills in the 4 s after it, and the bots that started a
Combat.avoid.hazard trigger_spell_id 1246986 episode within 1.5 s of it."""
import json, sqlite3, sys

path = sys.argv[1]
since = int(sys.argv[sys.argv.index('--since-ms') + 1]) if '--since-ms' in sys.argv else 0
db = sqlite3.connect(f'file:{path}?mode=ro', uri=True)
names = dict(db.execute('select guid, name from bot'))

def rows(where):
    q = f"select t, guid, payload from event where subsystem='Combat' and {where} and t >= ? order by t"
    return [(t, names.get(g, '?'), json.loads(p)) for t, g, p in db.execute(q, (since,))]

hits = [r for r in rows("feature='damage' and type='taken' and payload like '%\"spell\":1247030,%'")]
avoids = [r for r in rows("feature='avoid' and type='hazard' and payload like '%\"trigger_spell_id\":1246986%' and payload like '%\"what\":\"ground\"%'")]
snaps = [r for r in rows("feature='avoid' and type='hazard' and payload like '%\"what\":\"spot_snapshot\"%'")]

volleys = []
if snaps:
    for t, _, p in snaps:
        volleys.append((t, p['caster_guid'], p['spots'], p['cast_elapsed_ms'], p['players'].strip()))
else:
    last = {}
    for t, _, p in hits:
        src = p['source_guid']
        if src not in last or t - last[src] > 3000:
            volleys.append((t - 2500, src, None, None, ''))
        last[src] = t

import re
def members(players):
    return set(re.findall(r'([A-Za-z]+)\(', players))

# Each hit goes to one volley: of those at most 4 s before it whose snapshot names the hit bot (baseline: same rider),
# the one whose spears land nearest the hit.
assigned = {i: [] for i in range(len(volleys))}
for h in hits:
    best = None
    for i, (t, caster, spots, elapsed, players) in enumerate(volleys):
        if not (t <= h[0] <= t + 4000):
            continue
        if spots is None and caster != h[2]['source_guid']:
            continue
        if spots is not None and h[1] not in members(players):
            continue
        # the spear lands ~2.5 s after the snapshot (2 s cast + 0.5 s missile): the volley whose landing is nearest
        if best is None or abs(h[0] - (t + 2500)) < abs(h[0] - (volleys[best][0] + 2500)):
            best = i
    if best is not None:
        assigned[best].append(h)

total_hit = total_dead = total_spots = 0
print('volley_t caster spots elapsed_ms | hits(normal) kills | bots hit | bots starting an avoid (ms after snapshot)')
for i, (t, caster, spots, elapsed, players) in enumerate(volleys):
    normal = [h for h in assigned[i] if h[2]['outcome'] == 'normal']
    kills = [h for h in assigned[i] if h[2].get('killed')]
    party = members(players)
    avoid = [(a[1], a[0] - t) for a in avoids if t - 200 <= a[0] <= t + 2500 and (not party or a[1] in party)]
    first = {}
    for n, d in avoid:
        first.setdefault(n, d)
    total_hit += len(normal); total_dead += len(kills); total_spots += spots or 0
    print(f"{t} {caster[-12:]} {spots} {elapsed} | {len(normal)} {len(kills)} | "
          f"{','.join(sorted(set(h[1] for h in normal)))} | {','.join(f'{n}+{d}' for n, d in first.items())}")
print(f'volleys {len(volleys)} spots {total_spots} hits {total_hit} kills {total_dead}')

#!/usr/bin/env python3
"""Item 1266: Combat.avoid.hazard rows of the Echoing Maul response per instance, from a slice's bot event log.

    avoid-tally.py <bots-events.sqlite> --since-ms T

Instance of a bot = its last Group.run.enter row at or before the avoid row. Rows: what=carried (a bearer of 1242869
picked a spot; chosen in_place / ring / gather), carried_end (the mark is gone: nearest member yd at that moment),
carried_no_spot, and what=ground rows whose trigger_spell_id is 1242976 (an Echo's cast being left)."""
import json, sqlite3, sys, collections, statistics

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
since = int(sys.argv[sys.argv.index('--since-ms') + 1])
enters = collections.defaultdict(list)
for t, guid, p in db.execute("SELECT t, guid, payload FROM event WHERE subsystem='Group' AND feature='run' AND type='enter' AND t >= ? ORDER BY t", (since,)):
    enters[guid].append((t, json.loads(p).get('instance_id')))
def inst(guid, t):
    best = None
    for et, i in enters.get(guid, []):
        if et <= t:
            best = i
    return best
rows = collections.defaultdict(lambda: collections.Counter())
ends = collections.defaultdict(list)
chosen = collections.defaultdict(collections.Counter)
for t, guid, p in db.execute("SELECT t, guid, payload FROM event WHERE subsystem='Combat' AND feature='avoid' AND type='hazard' AND t >= ?", (since,)):
    d = json.loads(p)
    w = d.get('what')
    i = inst(guid, t)
    if w in ('carried', 'carried_end', 'carried_no_spot') and d.get('spell_id') == 1242869:
        rows[i][w] += 1
        if w == 'carried':
            chosen[i][d.get('chosen')] += 1
        if w == 'carried_end':
            ends[i].append(d.get('nearest_member_yd', -1))
    elif w == 'ground' and d.get('trigger_spell_id') == 1242976:
        rows[i]['echo_cast_ground'] += 1
print('instance | carried (spot picks) | chosen | carried_no_spot | carried_end | end nearest member > 8 yd | end nearest median | ground rows for Echo cast 1242976')
for i in sorted(rows, key=lambda x: (x is None, x)):
    r = rows[i]; e = [x for x in ends[i] if x >= 0]
    print(f"{i} | {r['carried']} | {dict(chosen[i])} | {r['carried_no_spot']} | {r['carried_end']} | {sum(1 for x in e if x > 8)}/{len(e)} | {statistics.median(e) if e else 0:.1f} | {r['echo_cast_ground']}")

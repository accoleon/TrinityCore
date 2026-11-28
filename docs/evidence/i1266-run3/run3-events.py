#!/usr/bin/env python3
"""Item 1266 run 3 (run 2's, plus least_bad, block_wait and the deaths): per-instance bot event counts on map 2825 (Den of Nalorakk) from a slice's bot event log.

    run2-events.py <bots-events.sqlite> --since-ms T [--until-ms T]

Instance of a bot = its last Group.run.enter row at or before the row. Counts: Combat.spacing.step_back
what=escape_too_far (all, and those whose source is Echo of Nalorakk), Combat.avoid.hazard cancel_cast / finish_cast
(by source), block / block_end (by why), reach_seen (first sightings, and casting 1242976), ground escapes from a reach
row (reach_entry 247301, hold_relaxed), carried picks by chosen. Combat.spacing.posture boss_stand_sample rows: the
ranged / healer stand's distance to Nalorakk 246404 at its first tick on him and 30 s later (median, min per instance).
Combat.spacing.posture arena_sample rows: each member's distance to the bot_boss_arena centre and to its nearest member."""
import json, sqlite3, sys, collections, statistics

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
since = int(sys.argv[sys.argv.index('--since-ms') + 1])
until = int(sys.argv[sys.argv.index('--until-ms') + 1]) if '--until-ms' in sys.argv else 1 << 62
enters = collections.defaultdict(list)
for t, guid, p in db.execute("SELECT t, guid, payload FROM event WHERE subsystem='Group' AND feature='run' AND type='enter' AND t >= ? AND t <= ? ORDER BY t", (since, until)):
    enters[guid].append((t, json.loads(p).get('instance_id')))
def inst(guid, t):
    best = None
    for et, i in enters.get(guid, []):
        if et <= t:
            best = i
    return best

c = collections.defaultdict(collections.Counter)
samples = collections.defaultdict(lambda: collections.defaultdict(list))
arena = collections.defaultdict(lambda: collections.defaultdict(list))
q = ("SELECT t, guid, feature, type, payload FROM event WHERE map=2825 AND subsystem='Combat' AND t >= ? AND t <= ? "
     "AND ((feature='spacing' AND type IN ('step_back','posture')) OR (feature='avoid' AND type='hazard'))")
for t, guid, feat, typ, p in db.execute(q, (since, until)):
    d = json.loads(p); w = d.get('what'); i = inst(guid, t)
    if typ == 'step_back' and w == 'escape_too_far':
        c[i]['escape_too_far'] += 1
        if 'Echo of Nalorakk' in str(d.get('source')):
            c[i]['escape_too_far_echo'] += 1
    elif typ == 'posture' and w == 'arena_sample' and d.get('arena_yd', 999) <= 45:   # in the room (not a run back)
        arena[i][d.get('role')].append((d.get('arena_yd'), d.get('nearest_member_yd'), d.get('victim_yd')))
    elif typ == 'posture' and w == 'boss_stand_sample' and d.get('entry') == 246404:
        samples[i][(d.get('posture'), d.get('at_s'))].append(d.get('victim_yd'))
    elif typ == 'hazard':
        if w in ('cancel_cast', 'finish_cast'):
            c[i][f"{w}:{d.get('source') if w == 'cancel_cast' else d.get('why')}"] += 1
            c[i][w] += 1
        elif w == 'least_bad':
            c[i]['least_bad'] += 1
            c[i][f"least_bad:{d.get('source')}"] += 1
        elif w == 'block_wait':
            c[i]['block_wait'] += 1
        elif w == 'block':
            c[i]['block'] += 1; c[i]['block_late'] += bool(d.get('late'))
        elif w == 'block_end':
            c[i][f"block_end:{d.get('why')}"] += 1
        elif w == 'reach_seen':
            c[i]['reach_seen_first' if d.get('first') else 'reach_seen_again'] += 1
            c[i]['reach_seen_casting_1242976'] += d.get('casting') == 1242976
            c[i]['reach_seen_friendly'] += bool(d.get('friendly'))
        elif w == 'ground' and d.get('reach_entry') == 247301:
            c[i]['reach_escape'] += 1; c[i]['reach_escape_hold_relaxed'] += bool(d.get('hold_relaxed'))
        elif w == 'ground' and d.get('hold_relaxed'):
            c[i]['other_escape_hold_relaxed'] += 1
        elif w == 'carried':
            c[i][f"carried:{d.get('chosen')}"] += 1
        elif w == 'carried_no_spot':
            c[i]['carried_no_spot'] += 1

deaths = collections.defaultdict(collections.Counter)
for t, guid, p in db.execute("SELECT t, guid, payload FROM event WHERE map=2825 AND subsystem='Combat' AND feature='death' AND type='died' AND t >= ? AND t <= ?", (since, until)):
    d = json.loads(p)
    deaths[inst(guid, t)][f"{d.get('killer_name')} {d.get('killer_entry')} spell {d.get('spell_id', d.get('killer_spell', '?'))}"] += 1
keys = sorted({k for v in c.values() for k in v})
print('instance | ' + ' | '.join(keys))
tot = collections.Counter()
for i in sorted(c, key=lambda x: (x is None, x or 0)):
    tot.update(c[i])
    print(f'{i} | ' + ' | '.join(str(c[i][k]) for k in keys))
print('pooled | ' + ' | '.join(str(tot[k]) for k in keys))
print()
print('instance | boss_stand_sample (posture, at_s): n, median yd, min yd')
for i in sorted(samples, key=lambda x: (x is None, x or 0)):
    print(f'{i} | ' + '; '.join(f'{k[0]}@{k[1]}s n={len(v)} med={statistics.median(v):.1f} min={min(v):.1f}' for k, v in sorted(samples[i].items())))
print()
print('instance | arena_sample per role (every 5 s in the arena, within 45 yd of its centre): n, median / max yd to the arena centre, median / min yd to the nearest member, median yd to the victim')
for i in sorted(arena, key=lambda x: (x is None, x or 0)):
    parts = []
    for role, v in sorted(arena[i].items()):
        a = [x[0] for x in v]; m = [x[1] for x in v if x[1] is not None and x[1] >= 0]; vy = [x[2] for x in v if x[2] is not None and x[2] >= 0]
        parts.append(f"{role} n={len(v)} centre {statistics.median(a):.1f}/{max(a):.1f} member {statistics.median(m) if m else 0:.1f}/{min(m) if m else 0:.1f} victim {statistics.median(vy) if vy else 0:.1f}")
    print(f'{i} | ' + '; '.join(parts))
print()
print('instance | deaths by killer')
for i in sorted(deaths, key=lambda x: (x is None, x or 0)):
    print(f'{i} | ' + '; '.join(f'{k}: {v}' for k, v in deaths[i].most_common()))

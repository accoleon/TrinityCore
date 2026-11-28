#!/usr/bin/env python3
"""Item 1266 run 2: whether every member sees each Echo of Nalorakk as a reach-row hazard (Combat.avoid.hazard
what=reach_seen), per case: dropped by a mark expiry, stopped by an Echoing Fury interception (seen again after the
charge), casting 1242976. Instance of a bot = its last Group.run.enter row at or before the row.

    reach-seen.py <bots-events.sqlite> <Server.log> --since-ms T --until-ms T"""
import sqlite3, json, collections, sys, re
d = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
since = int(sys.argv[sys.argv.index('--since-ms') + 1]); until = int(sys.argv[sys.argv.index('--until-ms') + 1])
enters = collections.defaultdict(list)
for t, g, p in d.execute("SELECT t, guid, payload FROM event WHERE subsystem='Group' AND feature='run' AND type='enter' AND t <= ? ORDER BY t", (until,)):
    enters[g].append((t, json.loads(p).get('instance_id')))
def inst(g, t):
    best = None
    for et, i in enters.get(g, []):
        if et <= t: best = i
    return best
seen = collections.defaultdict(lambda: collections.defaultdict(list))
for t, g, p in d.execute("SELECT t, guid, payload FROM event WHERE t >= ? AND t <= ? AND payload LIKE '%reach_seen%' ORDER BY t", (since, until)):
    j = json.loads(p); k = 'first' if j['first'] else ('casting' if j['casting'] == 1242976 else 'again')
    seen[(inst(g, t), j['source_guid'])][k].append((t, g, p))
log = open(sys.argv[2], errors='replace').read().split('\n')
def ids(rx): return set((int(m[1]), m[2]) for l in log if (m := re.search(rx, l)))
dropped = ids(r'\] i(\d+) Nalorakk: Echoing Maul mark expires on .*Echo of Nalorakk (Creature\S+)')
intercepted = ids(r'\] i(\d+) Echo of Nalorakk (Creature\S+): Echoing Fury')
cast = ids(r'\] i(\d+) Echo of Nalorakk (Creature\S+): Echoing Maul 1242976 at .* result 0')
def stat(s, k): return dict(sorted(collections.Counter(len({x[1] for x in seen[e][k]}) for e in s).items()))
print('members of the 5 that logged the sighting, per Echo (key: instance + creature guid):')
print('  dropped by a mark expiry', len(dropped), stat(dropped, 'first'))
print('  stopped by an Echoing Fury interception, seen again after the charge', len(intercepted), stat(intercepted, 'again'))
print('  casting 1242976 (result 0)', len(cast), stat(cast, 'casting'))
print('friendly=true lines:', sum(1 for e in seen.values() for k in e.values() for x in k if '"friendly":true' in x[2]))
e = next(e for e in sorted(dropped) if len({x[1] for x in seen[e]['first']}) == 5 and e in intercepted and seen[e]['casting'] and seen[e]['again'])
print('\nexample', e)
for l in log:
    if e[1] in l and f'] i{e[0]} ' in l: print('  Server.log:', l.strip()[:230])
for k in ('first', 'casting', 'again'):
    for t, g, p in seen[e][k][:5]: print(f'  event {k}: t={t} guid={g} {p}')

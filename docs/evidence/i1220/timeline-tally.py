#!/usr/bin/env python3
"""Item 1220: script_timeline predictions (Combat.heal.enemy_timer) against the script's logged cast starts.

    timeline-tally.py <bots-events.sqlite> <Server.log> [--since-ms T] [--until-ms T]

Event rows carry game_ms (the server clock at the emit), so a prediction's predicted start in the script log's clock is
game_ms + cast_ms. A cast is matched to the predictions of its spell in the same instance (instance of a bot = its last
Group.run.enter row) made at least 2 s ahead and within 3 s of it; the error is the latest such prediction's predicted start
minus the logged start."""
import json, re, sqlite3, sys, statistics, collections

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
log = sys.argv[2]
since = int(sys.argv[sys.argv.index('--since-ms') + 1]) if '--since-ms' in sys.argv else 0
until = int(sys.argv[sys.argv.index('--until-ms') + 1]) if '--until-ms' in sys.argv else 1 << 62
enters = collections.defaultdict(list)
for t, guid, p in db.execute("SELECT t, guid, payload FROM event WHERE subsystem='Group' AND feature='run' AND type='enter' AND t>=? AND t<=? ORDER BY t", (since, until)):
    enters[guid].append((t, json.loads(p).get('instance_id')))
def inst(guid, t):
    best = None
    for et, i in enters.get(guid, []):
        if et <= t:
            best = i
    return best

preds = collections.defaultdict(list)   # (spell, instance) -> [(game_ms, predicted_start_ms)]
src = collections.Counter()
for t, guid, p in db.execute("SELECT t, guid, payload FROM event WHERE subsystem='Combat' AND feature='heal' AND type='enemy_timer' AND t>=? AND t<=?", (since, until)):
    d = json.loads(p)
    src[(d['source'], d['entry'], d['spell'])] += 1
    if d['source'] == 'script_timeline' and 'game_ms' in d:
        preds[(d['spell'], inst(guid, t))].append((d['game_ms'], d['game_ms'] + d['cast_ms']))

pats = [
    (1242860, re.compile(r'\[(\d+)\] i(\d+) Nalorakk: Echoing Maul 1242860 on .* result (\d+)')),
    (1255385, re.compile(r'\[(\d+)\] i(\d+) Nalorakk: Forceful Roar 1255385 result (\d+)')),
    (1234233, re.compile(r'\[(\d+)\] The Hoardmonger \S+ instance (\d+): event Spoiled Supplies spell 1234233 result (\d+)')),
    (1235829, re.compile(r"\[(\d+)\] i(\d+) Fractured Shivercore \S+: Winter's Shroud 1235829 result (\d+)")),
]
casts = collections.defaultdict(list)
for line in open(log, errors='replace'):
    for spell, rx in pats:
        m = rx.search(line)
        if m and m.group(3) == '0':
            casts[spell].append((int(m.group(1)), int(m.group(2))))
print('enemy_timer rows by (source, entry, spell):')
for k, n in sorted(src.items(), key=lambda kv: (str(kv[0][0]), kv[0][2])):
    print('  ', k, n)
print()
print('spell    casts  predicted(>=2s,<=3s)  unpredicted  median|err|  max|err|  within500')
for spell, _ in pats:
    errs = []; none = 0
    for g, i in casts[spell]:
        c = [(gm, ps) for gm, ps in preds.get((spell, int(i)), []) if gm <= g - 2000 and abs(ps - g) <= 3000]
        if not c:
            none += 1
            continue
        errs.append(max(c)[1] - g)
    a = [abs(e) for e in errs]
    print(f'{spell:<8} {len(casts[spell]):<6} {len(errs):<21} {none:<12} {statistics.median(a) if a else "-":<12} {max(a) if a else "-":<9} {sum(1 for x in a if x <= 500)}')
    if '-v' in sys.argv:
        print('   errors', sorted(errs))

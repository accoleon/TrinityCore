#!/usr/bin/env python3
"""Item 1220 run 3: script_timeline predictions against the script's logged cast starts, lead measured on the predicted hit.

    timeline-tally2.py <bots-events.sqlite> <Server.log> [--since-ms T] [-v]

Rows: Combat.heal.enemy_timer, source script_timeline, game_ms = server clock at the emit. A step row (cast_ms < land_ms)
predicts the cast start game_ms + cast_ms and the hit game_ms + land_ms; a row listed during a cast (cast_ms == land_ms,
Echoing Maul only, spell 1242887) predicts the cast's end. A cast counts as predicted when a row of its spell in its
instance with land_ms >= 2000 precedes it (game_ms < start) and predicts a start within 3 s. Start error = the latest
such step row's predicted start minus the logged start. The same rule for every spell; for a spell with no cast time
land_ms == cast_ms, so the hit lead is the start lead. The start lead (start - game_ms of the earliest matching row) is
printed per spell as lead_med/lead_min."""
import json, re, sqlite3, sys, statistics, collections
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
log = sys.argv[2]
since = int(sys.argv[sys.argv.index('--since-ms') + 1]) if '--since-ms' in sys.argv else 0
enters = collections.defaultdict(list)
for t, guid, p in db.execute("SELECT t,guid,payload FROM event WHERE subsystem='Group' AND feature='run' AND type='enter' AND t>=? ORDER BY t", (since,)):
    enters[guid].append((t, json.loads(p).get('instance_id')))
def inst(guid, t):
    best = None
    for et, i in enters.get(guid, []):
        if et <= t: best = i
    return best
rows = collections.defaultdict(list)   # (spell, instance) -> dicts
bysrc = collections.Counter()
for t, guid, p in db.execute("SELECT t,guid,payload FROM event WHERE subsystem='Combat' AND feature='heal' AND type='enemy_timer' AND t>=?", (since,)):
    d = json.loads(p); bysrc[(d['source'], d['caster'], d['spell'])] += 1
    if d['source'] == 'script_timeline':
        rows[(d['spell'], inst(guid, t))].append(d)
pats = [
 (1242887, re.compile(r'\[(\d+)\] i(\d+) Nalorakk: Echoing Maul 1242860 on .* result (\d+)')),
 (1255385, re.compile(r'\[(\d+)\] i(\d+) Nalorakk: Forceful Roar 1255385 result (\d+)')),
 (1234233, re.compile(r'\[(\d+)\] The Hoardmonger \S+ instance (\d+): event Spoiled Supplies spell 1234233 result (\d+)')),
 (1235829, re.compile(r"\[(\d+)\] i(\d+) Fractured Shivercore \S+: Winter's Shroud 1235829 result (\d+)")),
]
casts = collections.defaultdict(list)
for line in open(log, errors='replace'):
    for spell, rx in pats:
        m = rx.search(line)
        if m and m.group(3) == '0': casts[spell].append((int(m.group(1)), int(m.group(2))))
print('enemy_timer script_timeline/boss_event rows by (source, caster, spell):')
for k, n in sorted(bysrc.items(), key=lambda kv: (kv[0][0], kv[0][2])):
    if k[0] in ('script_timeline', 'boss_event'): print('  ', k, n)
print('\nspell    casts  predicted  unpredicted  median|err|  max|err|  within500  start-lead median/min (ms)')
for spell, _ in pats:
    errs = []; none = []; leads = []
    for g, i in casts[spell]:
        c = [(r['game_ms'], r['game_ms'] + r['cast_ms']) for r in rows.get((spell, i), [])
             if r['game_ms'] < g and r['land_ms'] >= 2000 and r['cast_ms'] <= r['land_ms']
             and (r['cast_ms'] < r['land_ms'] or spell != 1242887) and abs(r['game_ms'] + r['cast_ms'] - g) <= 3000
             ]
        if not c: none.append((g, i)); continue
        errs.append(max(c)[1] - g); leads.append(g - min(c)[0])
    a = [abs(e) for e in errs]
    print(f'{spell:<8} {len(casts[spell]):<6} {len(errs):<10} {len(none):<12} {statistics.median(a) if a else "-":<12} {max(a) if a else "-":<9} {sum(1 for x in a if x <= 500):<10} {statistics.median(leads) if leads else "-"}/{min(leads) if leads else "-"}')
    if '-v' in sys.argv:
        print('   errors', sorted(errs)); print('   unpredicted (log ms, instance)', none)
# Maul: end prediction from rows listed during the cast
ee = []
for g, i in casts[1242887]:
    c = [r['game_ms'] + r['land_ms'] for r in rows.get((1242887, i), []) if r['cast_ms'] == r['land_ms'] and g <= r['game_ms'] <= g + 4000]
    if c: ee.append(c[-1] - (g + 4000))
a = [abs(e) for e in ee]
print(f'\nMaul rows listed during the cast: {len(ee)} of {len(casts[1242887])} casts; hit vs start+4000: median|err| {statistics.median(a) if a else "-"} max {max(a) if a else "-"}')
# first Maul per instance
print('\nfirst Echoing Maul per instance: predicted (step row >= 2 s hit ahead) / victims text of that row')
first = {}
for g, i in sorted(casts[1242887]): first.setdefault(i, g)
for i, g in sorted(first.items()):
    c = [r for r in rows.get((1242887, i), []) if r['game_ms'] < g and r['cast_ms'] < r['land_ms'] and r['land_ms'] >= 2000 and abs(r['game_ms'] + r['cast_ms'] - g) <= 3000]
    print(f'  i{i}: {"yes" if c else "NO"}', (c[0]['victims'][:110] if c else ''))

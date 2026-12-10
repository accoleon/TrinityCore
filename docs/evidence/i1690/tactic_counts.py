"""Encounter tactic casts in one Nek'zali pull: the Combat.rotation.cast events with a `tactic` field, per bot (spec) and
spell (the encounter's own players only: another group's pull can overlap in time), their verified outcome (the rotation's cast_verified / cast_unverified row for the same bot, spell and target within
2 s), the rules still in the rotations that cast at Restless Amani, and the Amani that reached the well (target_home_yd
under 8 at a tactic cast is not counted as reaching it; the well count is pull_notes' job).
usage: python3 -I tactic_counts.py <bots-events.sqlite> <encounter id>"""
import sys, json, sqlite3, collections
NAMES = {49576: 'Death Grip', 45524: 'Chains of Ice', 1715: 'Hamstring', 12323: 'Piercing Howl', 107570: 'Storm Bolt',
         5116: 'Concussive Shot', 195645: 'Wing Clip', 31589: 'Slow', 196840: 'Frost Shock', 334275: 'Curse of Exhaustion',
         116095: 'Disable', 119381: 'Leg Sweep', 853: 'Hammer of Justice', 5211: 'Mighty Bash', 102359: 'Mass Entanglement',
         339: 'Entangling Roots', 122: 'Frost Nova', 183218: 'Hand of Hindrance', 221562: 'Asphyxiate', 179057: 'Chaos Nova',
         19577: 'Intimidation', 132469: 'Typhoon', 51490: 'Thunderstorm', 357214: 'Wing Buffet'}
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
eid = int(sys.argv[2])
t0, t1 = db.execute('SELECT opened_ms, ended_ms FROM encounter WHERE id=?', (eid,)).fetchone()
players = {g: (n, s, r) for g, n, s, r in db.execute('SELECT guid, name, spec, role FROM encounter_player WHERE encounter=?', (eid,))}
casts = collections.Counter()
verbs = collections.Counter()
targets = collections.defaultdict(set)
rows = []
for guid, t, p in db.execute("SELECT guid, t, payload FROM event WHERE t BETWEEN ? AND ? AND feature='rotation' AND type='cast'", (t0, t1)):
    d = json.loads(p)
    if 'tactic' not in d or guid not in players:
        continue
    n, s, r = players.get(guid, ('?', 0, '?'))
    casts[(n, s, r, d['tactic'], NAMES.get(d['spell'], str(d['spell'])))] += 1
    verbs[d['tactic']] += 1
    targets[d['tactic']].add(d['target_guid'])
    rows.append((guid, t, d))
verified = collections.Counter()
for guid, t, d in rows:
    v = db.execute("SELECT type FROM event WHERE guid=? AND t BETWEEN ? AND ? AND feature='rotation' AND type IN ('cast_verified','cast_unverified') AND payload LIKE ? LIMIT 1",
                   (guid, t, t + 2000, f'%"spell":{d["spell"]},%')).fetchone()
    verified[(d['tactic'], v[0] if v else 'no_verification_row')] += 1
print(f'encounter {eid}: {len(rows)} tactic casts ({dict(verbs)}), distinct Restless Amani per verb {dict((k, len(v)) for k, v in targets.items())}')
print(f"{'bot':14} {'spec':>5} {'role':7} {'tactic':9} {'spell':20} casts")
for (n, s, r, v, sp), c in sorted(casts.items(), key=lambda kv: (kv[0][3], kv[0][0])):
    print(f'{n:14} {s:5} {r:7} {v:9} {sp:20} {c}')
print('verification:', dict(verified))
per = collections.Counter()
for (n, s, r, v, sp), c in casts.items():
    per[sp] += c
print('per spell:', dict(per))

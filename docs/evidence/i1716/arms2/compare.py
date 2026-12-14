"""Arms bot per-ability rows of each pull against the Warcraft Logs raid finder median Arms player xaWRKvnCAwPkVhg2#1
"Warrior-Arms 1" (actor 21) and the spec median; run from this directory: python3 compare.py > compare.txt"""
import json
REF = json.load(open('ref/nekzali-the-soulcoiler-xaWRKvnCAwPkVhg2-1.json'))
rp = [p for p in REF['players'] if p['actor_id'] == 21][0]
rdur = REF['duration_s']
PULLS = [('before', 'base (Yr#1 build, ilvl 284)', 1), ('before', 'median build', 2), ('before', 'median build', 5),
         ('before', 'median build', 6), ('after', 'base (Yr#1 build, ilvl 284)', 15), ('after', 'median build', 14),
         ('after', 'median build', 16), ('after', 'median build', 17),
         ('after', 'median build, Qd8#22 roster', 18), ('after', 'median build, Qd8#22 roster', 20),
         ('after', 'median build, Qd8#22 roster', 28), ('after', 'median build, Qd8#22 roster', 29)]
# our damage spell -> the reference's id for the same ability (Warcraft Logs names Execute's damage 5308)
MAP = {260798: '5308', 0: '1'}
rcasts = {int(k): v['n'] for k, v in rp['cast_counts'].items()}
rdmg = rp['abilities']['damage']
print('reference median player: xaWRKvnCAwPkVhg2#1 Warrior-Arms 1, item level %d, %.1f k/s over %.1f s, active %.0f%%'
      % (rp['item_level'], rp['damage_done']['per_s'] / 1000, rdur, 100 * rp['active_s'] / rdur))
print('reference casts per minute: ' + ', '.join('%s %.1f' % (v['name'], v['n'] * 60 / rdur) for k, v in sorted(rp['cast_counts'].items(), key=lambda kv: -kv[1]['n'])))
for when, what, enc in PULLS:
    d = json.load(open('enc%d-wcl.json' % enc))
    e = d['encounter']
    dur = e.get('duration_s') or e.get('duration')
    row = [r for r in d['damage'] if r['spec'] == 'Warrior-Arms'][0]
    print('\n%s, %s: encounter %d, %s, kill %.1f s, %s %.1f k/s, ratio to the spec median %.2f, active %.0f%%, deaths %d'
          % (when, what, enc, row['player'], dur, row['player'], row['dps'] / 1000, row['vs_ref'], row['active'], row['deaths']))
    print('  %-22s %6s %8s %9s %9s %9s %9s' % ('ability', 'casts', 'cast/min', 'ref c/min', 'per hit', 'crit%', 'k/s'))
    for s in sorted([s for s in d['spells'] if s['player'] == row['player'] and s['kind'] == 'damage'], key=lambda s: -s['amount'])[:12]:
        ref = rdmg.get(MAP.get(s['spell'], str(s['spell'])))
        rc = rcasts.get(s['spell'])
        print('  %-22s %6s %8.1f %9s %9d %9.0f %9.1f%s' % (s['name'][:22], s['casts'] or '-', (s['casts'] or 0) * 60 / dur,
              '%.1f' % (rc * 60 / rdur) if rc else '-', s['avg'], s['crit'], s['amount'] / dur / 1000,
              '   ref %.1f k/s, per cast %d' % (ref['amount'] / rdur / 1000, ref['per_cast'] or 0) if ref else ''))

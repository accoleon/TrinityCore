"""Per-character table of the week's Prey turn-ins from Server.log, each compared with expected.md.

usage: tables.py <Server.log>
"""
import re, sys
from collections import defaultdict

CHEST = {1: (275918, 275919), 2: (275822, 275917), 3: (275726, 275728)}
CURRENCY = {1: {3310: 25, 3392: 50, 3442: 10}, 2: {3310: 35, 3392: 75, 3443: 10},
            3: {3310: 50, 3392: 100, 3444: 10, 3445: 5}}
NAME = {1: 'Normal', 2: 'Hard', 3: 'Nightmare'}

hunts = defaultdict(list)
for line in open(sys.argv[1], encoding='utf-8', errors='replace'):
    if m := re.search(r'PreyRewards: (\w+) turned in quest (\d+) \(difficulty (\d)\): hunt (\d+) of the week, (\d+) of the difficulty, container (\d+)', line):
        who, quest, diff, hunt, nth, item = m[1], *map(int, m.groups()[1:])
        hunts[who].append(dict(quest=quest, diff=diff, hunt=hunt, nth=nth, item=item, cur={}, rank=None))
    elif m := re.search(r'PreyRewards: (\w+) currency (\d+) \+(\d+)', line):
        hunts[m[1]][-1]['cur'][int(m[2])] = int(m[3])
    elif m := re.search(r"PreyRewards: (\w+) Preyhunter's Journey rank (\d+), (\d+) toward", line):
        hunts[m[1]][-1]['rank'] = (int(m[2]), int(m[3]))

total = bad = 0
for who, rows in hunts.items():
    print(f'\n### {who}\n')
    print('| hunt | difficulty | quest | container | Mistcrests | Shards 3310 | Remnants 3392 | Journey +3515 | rank, toward next | as expected |')
    print('|---|---|---|---|---|---|---|---|---|---|')
    journey = 0
    for r in rows:
        want = dict(CURRENCY[r['diff']])
        want[3515] = 5000 if r['hunt'] == 1 else 1000 if r['hunt'] <= 4 else 50
        journey += want[3515]
        item = CHEST[r['diff']][0 if r['nth'] <= 2 else 1]
        ok = r['cur'] == want and r['item'] == item and r['rank'] == divmod(journey, 4000)
        total += 1
        bad += not ok
        crests = ', '.join(f'{c} x{n}' for c, n in r['cur'].items() if 3442 <= c <= 3445)
        print(f"| {r['hunt']} | {NAME[r['diff']]} {r['nth']} | {r['quest']} | {r['item']} {'chest' if r['nth'] <= 2 else 'sack'} "
              f"| {crests} | {r['cur'].get(3310)} | {r['cur'].get(3392)} | {r['cur'].get(3515)} | {r['rank'][0]}, {r['rank'][1]} | {'yes' if ok else 'NO'} |")
print(f'\n{total} turn-ins, {bad} differ from the expected values.')

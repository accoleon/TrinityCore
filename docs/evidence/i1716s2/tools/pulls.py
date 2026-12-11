"""One line per pull from the telemetry players reports (pullN-players.txt) and idle.py --json files (pullN-idle.json):
kill time, deaths, raid damage ratio, the ranged and healer specs' damage and healing ratios, and the ranged idle from
walking-add shares and stand releases.

usage: pulls.py <evidence dir> <pull>...
"""
import json
import re
import sys

d = sys.argv[1]
SPECS = ['Mage-Arcane', 'Druid-Balance', 'Evoker-Devastation', 'Hunter-BeastMastery', 'DemonHunter-Devourer']
HEAL = ['Priest-Discipline', 'Druid-Restoration', 'Monk-Mistweaver', 'Paladin-Holy']
for p in sys.argv[2:]:
    txt = open(f'{d}/pull{p}-players.txt').read()
    kill = re.search(r'^kill time ([\d.]+) s', txt, re.M).group(1)
    raid = re.search(r'^Raid damage done .* ratio ([\d.]+)', txt, re.M).group(1)
    deaths = sum(int(line.split()[-1]) for line in txt.split('Damage done', 1)[1].split('\n\n', 1)[0].splitlines()[2:]
                 if line.strip())
    per = {}
    block = txt.split('Per spec: players and median k/s per player', 1)[1].split('\n\n', 1)[0].splitlines()[2:]
    for line in block:
        f = line.split()
        if len(f) >= 13:
            per[f[0]] = (f[6], f[9])
    idle = json.load(open(f'{d}/pull{p}-idle.json'))
    ranged = [b for b in idle['bots'] if b['kind'] == 'ranged']
    share = sum(b['idle']['share_oor'] + b['idle']['no_slot'] for b in ranged)
    oor = sum(len(b['shares_out_of_range']) for b in ranged)
    beyond = sum(len(b['shares_assigned_beyond_range']) for b in ranged)
    result = 'kill' if ', kill, ' in txt.splitlines()[0] else 'not a kill'
    print(f"pull {p}: {result} {kill} s, deaths {deaths}, "
          f"raid dps ratio {raid}; dps ratio " + ' '.join(f"{s.split('-')[1]} {per.get(s, ('-', '-'))[0]}" for s in SPECS)
          + '; hps ratio ' + ' '.join(f"{s.split('-')[1]} {per.get(s, ('-', '-'))[1]}" for s in HEAL)
          + f"; ranged share+release idle {share:.1f} s, shares assigned beyond cast range {beyond}, shares refused out of range 2.5 s on {oor}")

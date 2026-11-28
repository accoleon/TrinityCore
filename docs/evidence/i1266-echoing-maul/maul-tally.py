#!/usr/bin/env python3
"""Per-instance Echoing Maul tally from a Server.log window (scripts.nalorakk lines, item 1266).

    maul-tally.py Server.log [--radius 8]

Per instance: Nalorakk fights (engage lines), Echoing Maul casts, marks per cast, mark expiries and the nearest other
player at each, Echoes dropped, Fury sends, 1242887 hits per member in the first 60 s of each fight, defeats/evades."""
import re, sys, collections, statistics

path = sys.argv[1]
radius = float(sys.argv[sys.argv.index('--radius') + 1]) if '--radius' in sys.argv else 8.0
T = r'\[(\d+)\] i(\d+) '
re_engage = re.compile(T + r'Nalorakk: engaged by')
re_evade = re.compile(T + r'Nalorakk: evades')
re_defeat = re.compile(r'Den of Nalorakk: i(\d+) Nalorakk defeated')
re_marks = re.compile(T + r'Nalorakk: Echoing Maul marks (\d+) of (\d+) players')
re_expire = re.compile(T + r'Nalorakk: Echoing Maul mark expires on (\S+) at \(([-\d.]+), ([-\d.]+)\): nearest other player (\S+) at ([\d.]+) yd, (\d+) within .*Echo of Nalorakk (\S+)')
re_removed = re.compile(T + r'Nalorakk: Echoing Maul mark removed from (\S+)')
re_hits = re.compile(T + r'Echoing Maul 1242887 by (.+?) at \(([-\d.]+), ([-\d.]+)\) hits (\d+): ?(.*)$')
re_fury = re.compile(T + r'Nalorakk: Fury of the War God sends (\d+) Echoes')
re_echo_cast = re.compile(T + r'Echo of Nalorakk \S+: Echoing Maul 1242976 at')

inst = collections.defaultdict(lambda: {'engages': [], 'evades': 0, 'defeated': 0, 'casts': 0, 'marks': [], 'expire': [],
    'removed': 0, 'echo_dropped': 0, 'fury': [], 'echo_casts': 0, 'hits60': collections.Counter(), 'hits60_first': collections.Counter(), 'hits_all': collections.Counter(),
    'blasts': 0, 'blast_targets': []})
for line in open(path, errors='replace'):
    if 'scripts.nalorakk' not in line and 'Nalorakk' not in line:
        continue
    if m := re_engage.search(line):
        inst[m[2]]['engages'].append(int(m[1])); continue
    if m := re_evade.search(line):
        inst[m[2]]['evades'] += 1; continue
    if m := re_defeat.search(line):
        inst[m[1]]['defeated'] += 1; continue
    if m := re_marks.search(line):
        d = inst[m[2]]; d['casts'] += 1; d['marks'].append(int(m[3])); continue
    if m := re_expire.search(line):
        d = inst[m[2]]; d['expire'].append(float(m[7])); d['echo_dropped'] += m[9] != 'not'; continue
    if m := re_removed.search(line):
        inst[m[2]]['removed'] += 1; continue
    if m := re_fury.search(line):
        inst[m[2]]['fury'].append(int(m[3])); continue
    if m := re_echo_cast.search(line):
        inst[m[2]]['echo_casts'] += 1; continue
    if m := re_hits.search(line):
        d = inst[m[2]]; t = int(m[1]); names = [n.strip() for n in m[7].split(',') if n.strip()]
        d['blasts'] += 1; d['blast_targets'].append(len(names))
        start = max([e for e in d['engages'] if e <= t], default=None)
        for n in names:
            d['hits_all'][n] += 1
            if start is not None and t - start <= 60000:
                d['hits60'][n] += 1
                if start == d['engages'][0]:
                    d['hits60_first'][n] += 1

print(f'instance | fights | defeated | evades | maul casts | marks/cast | expiries | removed | expiry nearest >{radius:g} yd | nearest median | echoes dropped | echo 1242976 casts | fury sends | blasts | mean targets/blast | 1242887 hits per member, first 60 s of each fight | same, first fight only')
for i, d in sorted(inst.items(), key=lambda kv: int(kv[0])):
    if not d['engages'] and not d['casts']:
        continue
    ex = d['expire']
    far = sum(1 for x in ex if x > radius)
    marks = collections.Counter(d['marks'])
    print(f"{i} | {len(d['engages'])} | {d['defeated']} | {d['evades']} | {d['casts']} | {dict(sorted(marks.items()))} | {len(ex)} | {d['removed']} | {far}/{len(ex)} | "
          f"{statistics.median(ex) if ex else 0:.1f} | {d['echo_dropped']} | {d['echo_casts']} | {d['fury']} | {d['blasts']} | "
          f"{statistics.mean(d['blast_targets']) if d['blast_targets'] else 0:.2f} | {dict(sorted(d['hits60'].items()))} | {dict(sorted(d['hits60_first'].items()))}")

#!/usr/bin/env python3
"""Per-instance Echoing Maul tally from a Server.log window (scripts.nalorakk lines, item 1266).

    maul-tally.py Server.log [--radius 8]

Per instance: Nalorakk fights (engage lines), Echoing Maul casts, marks per cast, mark expiries and the nearest other
player at each, Echoes dropped, Fury sends, 1242887 hits per member in the first 60 s of each fight, defeats/evades.
Run 2 columns: Spectral Slash 1255577 lines (an Echo slashing its nearest player within 10 yd) per member and per fight
minute, Echoing Fury 1243408 interceptions, Echoes that reached Zul'jarra (Demoralizing Scream), per instance and pooled."""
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
re_slash = re.compile(T + r'Echo of Nalorakk \S+: Spectral Slash \d+ on (\S+)')
re_fury_int = re.compile(T + r'Echo of Nalorakk \S+: Echoing Fury \d+ on (\S+)')
re_reached = re.compile(T + r'Echo of Nalorakk \S+ reached Zul')
re_t = re.compile(T)

inst = collections.defaultdict(lambda: {'engages': [], 'evades': 0, 'defeated': 0, 'casts': 0, 'marks': [], 'expire': [],
    'removed': 0, 'echo_dropped': 0, 'fury': [], 'echo_casts': 0, 'hits60': collections.Counter(), 'hits60_first': collections.Counter(), 'hits_all': collections.Counter(),
    'blasts': 0, 'blast_targets': [], 'slash': collections.Counter(), 'intercept': collections.Counter(), 'reached': 0,
    'first_t': None, 'last_t': None})
for line in open(path, errors='replace'):
    if 'scripts.nalorakk' not in line and 'Nalorakk' not in line:
        continue
    if m := re_t.search(line):
        d = inst[m[2]]; t = int(m[1])
        if d['first_t'] is None: d['first_t'] = t
        d['last_t'] = t
    if m := re_slash.search(line):
        inst[m[2]]['slash'][m[3]] += 1; continue
    if m := re_fury_int.search(line):
        inst[m[2]]['intercept'][m[3]] += 1; continue
    if m := re_reached.search(line):
        inst[m[2]]['reached'] += 1; continue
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

print()
print('instance | fights | fury sends total | Echoing Fury intercepts | reached Zul\'jarra | reached per Fury | Spectral Slash lines | per member | slash per member per fight-minute (engage to last script line)')
tot = collections.Counter()
for i, d in sorted(inst.items(), key=lambda kv: int(kv[0])):
    if not d['engages']:
        continue
    sent = sum(d['fury']); furies = len(d['fury'])
    mins = max((d['last_t'] - d['engages'][0]) / 60000, 1e-6)
    sl = sum(d['slash'].values()); members = max(len(d['slash']) or 1, 1)
    tot.update({'fights': len(d['engages']), 'sent': sent, 'furies': furies, 'int': sum(d['intercept'].values()), 'reached': d['reached'], 'slash': sl, 'defeated': d['defeated'], 'mins': mins})
    print(f"{i} | {len(d['engages'])} | {sent} | {sum(d['intercept'].values())} {dict(sorted(d['intercept'].items()))} | {d['reached']} | "
          f"{d['reached'] / furies if furies else 0:.2f} | {sl} | {dict(sorted(d['slash'].items()))} | {sl / 5 / mins:.2f}")
print(f"pooled | fights {tot['fights']} | defeated {tot['defeated']} | fury sends {tot['sent']} over {tot['furies']} Furies | intercepts {tot['int']} | reached Zul'jarra {tot['reached']} "
      f"({tot['reached'] / tot['furies'] if tot['furies'] else 0:.2f} per Fury) | Spectral Slash {tot['slash']} ({tot['slash'] / 5 / tot['mins'] if tot['mins'] else 0:.2f} per member per fight-minute)")

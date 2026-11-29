#!/usr/bin/env python3
"""Item 1266 run 3: per-instance Nalorakk tally from a Server.log window (scripts.nalorakk lines).

    run3-tally.py Server.log [--radius 8] [--since-ms T] [--until-ms T] [--max-instance N]

Per instance: fights (engage lines), defeats, evades; Fury of the War God starts and the spacing between them (the
script's "N ms after the last Fury ended" and start-to-start), Mauls per Fury (Mauls since the previous Fury start),
the channel length and how it ended; Echoes sent per Fury, the activation gaps (consecutive "activated k of n" lines),
returns to the drop point by cause; Echoing Fury intercepts, Echoes that reached Zul'jarra; Spectral Slash lines per
member per fight-minute; mark expiries with no other player within --radius yd; 1242887 hits per member in the first
60 s of each fight."""
import re, sys, collections, statistics

path = sys.argv[1]
radius = float(sys.argv[sys.argv.index('--radius') + 1]) if '--radius' in sys.argv else 8.0
since = int(sys.argv[sys.argv.index('--since-ms') + 1]) if '--since-ms' in sys.argv else 0
until = int(sys.argv[sys.argv.index('--until-ms') + 1]) if '--until-ms' in sys.argv else 1 << 62
# --max-instance N: only instances 1..N (a finder's next round takes the higher ids)
maxi = int(sys.argv[sys.argv.index('--max-instance') + 1]) if '--max-instance' in sys.argv else 1 << 30
T = r'\[(\d+)\] i(\d+) '
R = {
    'engage': re.compile(T + r'Nalorakk: engaged by'),
    'evade': re.compile(T + r'Nalorakk: evades'),
    'maul': re.compile(T + r'Nalorakk: Echoing Maul 1242860 on \S+ result (\d+)'),
    'marks': re.compile(T + r'Nalorakk: Echoing Maul marks (\d+) of (\d+) players'),
    'expire': re.compile(T + r'Nalorakk: Echoing Maul mark expires on (\S+) at .*?nearest other player (\S+) at ([\d.]+) yd'),
    'hits': re.compile(T + r'Echoing Maul 1242887 by (.+?) at \(([-\d.]+), ([-\d.]+)\) hits (\d+): ?(.*)$'),
    'fury': re.compile(T + r'Nalorakk: Fury of the War God 1243002 at 100 energy.*?, (\d+) ms after the last Fury ended'),
    'sends': re.compile(T + r'Nalorakk: Fury of the War God sends (\d+) Echoes'),
    'activated': re.compile(T + r'Nalorakk: Echo of Nalorakk \S+ activated (\d+) of (\d+) at \+(\d+) ms'),
    'channel': re.compile(T + r'Nalorakk: Fury of the War God channel ends \((.+?)\) after (\d+) ms: (\d+) of (\d+) Echoes activated'),
    'returns': re.compile(T + r'Echo of Nalorakk \S+ returns to its drop point .*? after (.+?) \(([\d.]+) yd\)'),
    'vanish': re.compile(T + r'Echo of Nalorakk \S+ vanishes after'),
    'slash': re.compile(T + r'Echo of Nalorakk \S+: Spectral Slash \d+ on (\S+)'),
    'intercept': re.compile(T + r'Echo of Nalorakk \S+: Echoing Fury \d+ on (\S+)'),
    'reached': re.compile(T + r'Echo of Nalorakk \S+ reached Zul'),
    'roar': re.compile(T + r'Nalorakk: Forceful Roar 1255385 result'),
}
re_defeat = re.compile(r'Den of Nalorakk: i(\d+) Nalorakk defeated')
re_t = re.compile(T)

def new():
    return {'engages': [], 'evades': 0, 'defeated': 0, 'mauls': [], 'marks': [], 'expire': [], 'fury': [], 'fury_gap_end': [],
            'mauls_per_fury': [], 'sends': [], 'act': [], 'channel': [], 'returns': collections.Counter(), 'return_yd': [],
            'vanish': 0, 'slash': collections.Counter(), 'intercept': collections.Counter(), 'reached': 0, 'roar': 0,
            'hits60': collections.Counter(), 'first_t': None, 'last_t': None, '_maul_since_fury': 0, '_last_act': None}
inst = collections.defaultdict(new)
for line in open(path, errors='replace'):
    if 'Nalorakk' not in line:
        continue
    if m := re_defeat.search(line):
        if int(m[1]) <= maxi:
            inst[m[1]]['defeated'] += 1
        continue
    m = re_t.search(line)
    if not m:
        continue
    t = int(m[1])
    if t < since or t > until or int(m[2]) > maxi:
        continue
    d = inst[m[2]]
    if d['first_t'] is None:
        d['first_t'] = t
    d['last_t'] = t
    for k, rx in R.items():
        mm = rx.search(line)
        if not mm:
            continue
        if k == 'engage':
            d['engages'].append(t); d['_maul_since_fury'] = 0; d['_fight_fury'] = None
        elif k == 'evade':
            d['evades'] += 1
        elif k == 'maul':
            if mm[3] == '0':
                d['mauls'].append(t); d['_maul_since_fury'] += 1
        elif k == 'marks':
            d['marks'].append(int(mm[3]))
        elif k == 'expire':
            d['expire'].append(float(mm[5]))
        elif k == 'fury':
            prev = d['fury'][-1] if d['fury'] and d['engages'] and d['fury'][-1] > d['engages'][-1] else None
            d['fury'].append(t)
            if prev:
                d['fury_gap_end'].append((t - prev, int(mm[3])))
            d['mauls_per_fury'].append(d['_maul_since_fury']); d['_maul_since_fury'] = 0
        elif k == 'sends':
            d['sends'].append(int(mm[3])); d['_last_act'] = None
        elif k == 'activated':
            if d['_last_act'] is not None:
                d['act'].append(int(mm[5]) - d['_last_act'])
            d['_last_act'] = int(mm[5])
        elif k == 'channel':
            d['channel'].append((int(mm[4]), mm[3], int(mm[6])))
        elif k == 'returns':
            d['returns'][mm[3]] += 1; d['return_yd'].append(float(mm[4]))
        elif k == 'vanish':
            d['vanish'] += 1
        elif k == 'slash':
            d['slash'][mm[3]] += 1
        elif k == 'intercept':
            d['intercept'][mm[3]] += 1
        elif k == 'reached':
            d['reached'] += 1
        elif k == 'roar':
            d['roar'] += 1
        elif k == 'hits':
            names = [n.strip() for n in mm[7].split(',') if n.strip()]
            start = max([e for e in d['engages'] if e <= t], default=None)
            if start is not None and t - start <= 60000:
                for n in names:
                    d['hits60'][n] += 1
        break

def med(v):
    return f'{statistics.median(v):.0f}' if v else '-'

print('## Timeline (Fury spacing start-to-start in s; the script\'s gap from the last channel end in s; Mauls per Fury; channel s, how it ended, Echoes)')
for i, d in sorted(inst.items(), key=lambda kv: int(kv[0])):
    if not d['engages']:
        continue
    gaps = [round(g / 1000, 1) for g, _ in d['fury_gap_end']]
    from_end = [round(e / 1000, 1) for _, e in d['fury_gap_end']]
    print(f"i{i} | fights {len(d['engages'])} defeated {d['defeated']} evades {d['evades']} | Furies {len(d['fury'])} | start-to-start {gaps} | "
          f"after channel end {from_end} | Mauls per Fury {d['mauls_per_fury']} | Forceful Roar {d['roar']} | "
          f"channels {[(round(c / 1000, 1), w, n) for c, w, n in d['channel']]}")

print()
print('## Echoes (sent per Fury; activation gap ms median/min/max; returns by cause; vanished; intercepts; reached Zul\'jarra)')
tot = collections.Counter()
allacts = []
for i, d in sorted(inst.items(), key=lambda kv: int(kv[0])):
    if not d['engages']:
        continue
    a = d['act']; allacts += a
    furies = len(d['sends'])
    print(f"i{i} | sent {d['sends']} | gaps n={len(a)} med {med(a)} min {min(a) if a else '-'} max {max(a) if a else '-'} | returns {dict(d['returns'])} "
          f"(median {med(d['return_yd'])} yd) | vanished {d['vanish']} | intercepts {sum(d['intercept'].values())} {dict(sorted(d['intercept'].items()))} | "
          f"reached {d['reached']} ({d['reached'] / furies if furies else 0:.2f} per Fury)")
    tot.update({'sent': sum(d['sends']), 'furies': furies, 'int': sum(d['intercept'].values()), 'reached': d['reached'],
                'ret': sum(d['returns'].values()), 'fights': len(d['engages']), 'defeated': d['defeated']})
print(f"pooled | fights {tot['fights']} defeated {tot['defeated']} | sent {tot['sent']} over {tot['furies']} Furies | activation gaps med {med(allacts)} ms | "
      f"returns {tot['ret']} | intercepts {tot['int']} | reached {tot['reached']} ({tot['reached'] / tot['furies'] if tot['furies'] else 0:.2f} per Fury)")

print()
print(f'## Members (Spectral Slash per member per fight-minute; mark expiries with no other player within {radius:g} yd; 1242887 hits per member, first 60 s of each fight)')
sl_tot = 0; mins_tot = 0.0; far_tot = 0; ex_tot = 0
for i, d in sorted(inst.items(), key=lambda kv: int(kv[0])):
    if not d['engages']:
        continue
    mins = max((d['last_t'] - d['engages'][0]) / 60000, 1e-6)
    sl = sum(d['slash'].values()); sl_tot += sl; mins_tot += mins
    ex = d['expire']; far = sum(1 for x in ex if x > radius); far_tot += far; ex_tot += len(ex)
    print(f"i{i} | fight-minutes {mins:.1f} | Spectral Slash {sl} {dict(sorted(d['slash'].items()))} = {sl / 5 / mins:.2f} per member-minute | "
          f"Mauls {len(d['mauls'])} marks {collections.Counter(d['marks'])} | expiries clear {far}/{len(ex)} | hits60 {dict(sorted(d['hits60'].items()))}")
print(f"pooled | Spectral Slash {sl_tot} = {sl_tot / 5 / mins_tot if mins_tot else 0:.2f} per member per fight-minute | expiries clear {far_tot}/{ex_tot}")

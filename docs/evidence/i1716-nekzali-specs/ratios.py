"""Per-bot ratio to its own reference player, from `telemetry <slice> encounter N --ref --players` outputs.

usage: python3 ratios.py BEFORE[,BEFORE2] AFTER1 [AFTER2 ...]
"""
import re
import sys

PAT = re.compile(r'^(\S+)\s+(\S+)\s+against .*\n.*\n.*\n\s+active ([\d.]+) s / ([\d.]+) s\s+damage ([\d.]+) / ([\d.]+) k/s'
                 r'\s+healing ([\d.]+) / ([\d.]+) k/s', re.M)
HEALERS = ('Druid-Restoration', 'Monk-Mistweaver', 'Priest-Discipline', 'Paladin-Holy')


def read(path):
    out = {}
    for m in PAT.finditer(open(path).read()):
        d, dr, h, hr = map(float, m.group(5, 6, 7, 8))
        out[m.group(1)] = (m.group(2), d / dr if dr else 0.0, h / hr if hr else 0.0)
    return out


def mean(xs):
    return sum(xs) / len(xs) if xs else float('nan')


before = [read(p) for p in sys.argv[1].split(',')]
after = [read(p) for p in sys.argv[2:]]
print(f"{'bot':12} {'spec':22} {'metric':7} {'before':>10} {'after (each pull)':>18} {'after mean':>10} {'delta':>7}")
for name in sorted(before[0], key=lambda n: (before[0][n][0], n)):
    spec = before[0][name][0]
    metrics = [(2, 'healing')] if spec in HEALERS else [(1, 'damage')]
    if spec == 'Druid-Guardian':
        metrics.append((2, 'healing'))
    for idx, metric in metrics:
        b = [r[name][idx] for r in before if name in r]
        a = [r[name][idx] for r in after if name in r]
        print(f"{name:12} {spec:22} {metric:7} {' '.join(f'{x:.2f}' for x in b):>10} "
              f"{' '.join(f'{x:.2f}' for x in a):>18} {mean(a):10.2f} {mean(a) - mean(b):+7.2f}")

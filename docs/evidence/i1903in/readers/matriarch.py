"""matriarch.py SETS: Matriarch swings that landed on the tank: raw size by the Yearlings that had died in the fight within the last 60 s, and by gather the Yearlings dead, Matriarchs alive at the first death."""
import sys
from lib import *
if __name__ == '__main__':
    A = G(*sys.argv[1].split(',')); by = collections.defaultdict(list)
    for g in A:
        f = g['f']; dead = sorted(r[0] for r in f['D'].span(g['t0'], g['te']) if r[3] == 241809 and r[5]); mult = 1.07 ** 9 * 1.1 ** (g['lv'] - 10)
        for r in f['T'].span(g['t0'], g['te']):
            if r[3] == 241808 and r[1] == 'Brew' and r[4] == 0 and r[11]: by[g['lv'], sum(d < r[0] for d in dead)].append((r[5] + r[6]) / 1e3)
    for k, v in sorted(by.items()): print(k, 'n', len(v), 'raw k (removed + absorbed) median', round(med(v)), 'p90', round(q(v, .9)[0]))

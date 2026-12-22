"""enrage.py SETS: gathers in which three or more Yearlings died: what each Matriarch's enrage (Mother's Wrath, 50 % a stack, 60 s) did to the tank. For every removal (Shiv, Soothe, Paralysis): the Yearlings dead and alive at it.
`share` = the tank's maximum healths a second its landed Matriarch swings take raw from the first Yearling's death to the last Matriarch's or the first member's; `x` the mean swing over its base."""
import sys
from lib import *
from causes import BASE, cause
REM = {5938: 'Shiv', 2908: 'Soothe', 115078: 'Paralysis'}
if __name__ == '__main__':
    R = []
    for g in G(*sys.argv[1].split(',')):
        f = g['f']; y = sorted(r[0] for r in f['D'].span(g['t0'], g['te'] + 1) if r[3] == 241809 and r[5]); ny = sum(x[2] == 241809 for x in g['met'].values()); m = {u: x for u, x in g['met'].items() if x[2] == 241808}
        if ny < 3 or not m or not y or g['boss']: continue
        end = min(g['deaths'][0][0] if g['deaths'] else 1e9, max([r[0] for r in f['D'].span(g['t0'], g['te'] + 1) if r[3] == 241808 and r[5]] or [g['te']]))
        sw = [(r[5] + r[6]) / 1e3 / BASE[g['lv']] for r in f['T'].span(y[0], end + .1) if r[3] == 241808 and r[4] == 0 and r[11] and r[1] == 'Brew']
        rem = sorted((s, REM[sp]) for s, w, sp, _ in f['casts'] if sp in REM and y[0] - 1 <= s <= end + .1); left = {n: [x for x in f['C'].get(sp, []) if x < y[0] - 1][-1:] for sp, n in REM.items()}
        w = cause(g)[0] if g['deaths'] else '-'
        R.append((g, w, sum(sw) / max(1, len(sw)), max(sw, default=0), rem, y, end))
        print(f"{g['set']} {g['s']} +{g['lv']} #{g['i']} pulls {g['pulls']} Matriarchs {len(m)} Yearlings {ny} | deaths of Yearlings over {y[-1]-y[0]:.0f} s | swings {len(sw)} mean x{sum(sw)/max(1,len(sw)):.1f} max x{max(sw, default=0):.1f} in {end-y[0]:.0f} s | removals {[(n, 'dead %d of %d' % (sum(a <= s for a in y), len(y)), round(s-y[0],1)) for s, n in dict.fromkeys(rem)]} | {w}{' WIPE' if g['wipe'] else ''}")
    A = [r for r in R]; early = [n for g, w, a, b, rem, y, e in A for s, n in dict.fromkeys(rem) if sum(x <= s for x in y) < len(y)]; late = [n for g, w, a, b, rem, y, e in A for s, n in dict.fromkeys(rem) if sum(x <= s for x in y) == len(y)]
    print('removals before the last Yearling died', collections.Counter(early), 'after', collections.Counter(late))
    for lo, hi in ((0, 1.4), (1.4, 2), (2, 2.6), (2.6, 9)): v = [r for r in A if lo <= r[2] < hi]; print(f'mean swing x{lo}-{hi}: gathers {len(v)}, with a death {sum(bool(r[0]["deaths"]) for r in v)}, by an enraged Matriarch {sum(r[1] == "enraged Matriarch" for r in v)}')

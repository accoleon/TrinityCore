"""calib.py base|tree: the projected chance of a death against the recorded ones, over the seconds each gather had: by set, key level, creatures, the healer's cooldowns, and whose death it was."""
import sys, math, collections as C, replay as R
def table(L, sets, const=None, title='', **over):
    F = [f for f in R.load(*sets) if R.judged(f)]
    if const: L.constants(*const)
    rows = []
    for f in F:
        T = R.targets(f); x, o = R.project(L, f, T, **over); o[0] = min(o[0], 50); o[1] = min(o[1], 50); rows.append((f, 1 - math.exp(-o[0]), 1 - math.exp(-o[1]), 1 - math.exp(-o[0] - o[1]), f['deaths'][0][1] if f['deaths'] else None))
    print(f'== {title} {"+".join(sets)}: gathers {len(rows)} | tank deaths expected, seen | others expected, seen | any expected, seen | Brier')
    def line(name, v):
        if v: print(f'{name:28} {len(v):4} | {sum(x[1] for x in v):5.1f} {sum(x[4] == "t" for x in v):2} | {sum(x[2] for x in v):5.1f} {sum(x[4] in ("d", "h") for x in v):2} | {sum(x[3] for x in v):5.1f} {sum(x[4] is not None for x in v):2} | {sum((x[3] - (x[4] is not None)) ** 2 for x in v) / len(v):.3f}')
    line('all', rows)
    for lv in (20, 24):
        for b in ('1-4', '5-7', '8-11', '12+'): line(f'+{lv} creatures {b}', [x for x in rows if x[0]['level'] == lv and R.band(R.size(x[0])) == b])
        for n, t in (('healer cooldowns down', lambda g: g < .5), ('healer cooldowns up', lambda g: g >= .5)): line(f'+{lv} {n}', [x for x in rows if x[0]['level'] == lv and t(x[0]['d']['group_ready'])])
    for a, b in ((0, .05), (.05, .1), (.1, .2), (.2, .3), (.3, .5), (.5, 1.1)): line(f'chance {a:.2f} to {min(b, 1):.2f}', [x for x in rows if a <= x[3] < b])
if __name__ == '__main__':
    R.health(R.load('no', 'nb', 'mj')); L = R.lib('base', '88ea960363c') if 'base' in sys.argv else R.lib('tree')
    for s in (('nb', 'mj'), ('no',)): table(L, s, title=sys.argv[1])

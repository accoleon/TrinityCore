"""tank.py: what of the damage on the tank reaches its health and what its own healing gives back, by the damage that came in the same 5 s (of its maximum health a second)."""
import replay as R, math, collections as C
def table(sets, spec):
    B = C.defaultdict(lambda: [0] * 7); edges = [0, .05, .1, .15, .2, .3, .4, .6, 9]
    for f in R.load(*sets):
        if f['spec'] != spec: continue
        q = f['maxhp'].get('t', 1.75e6); n = int(R.until(f))
        for i in range(4, n, 5):
            s = lambda k: sum(f[k][i - 4:i + 1]) / 5 / q
            raw = s('t_raw'); lost = s('t_lost'); own = s('t_own_heal'); eff = s('t_own_eff'); ext = s('t_ext_heal'); a = B[next(j for j in range(8) if raw < edges[j + 1])]
            for j, v in enumerate((1, raw, lost, own, eff, ext, max(0, lost - eff - ext) ** 2)): a[j] += v
    print(spec, '+'.join(sets), '| damage a second of its health | windows, damage, lost of it, own healing of it, effective, others | mean square beyond')
    for j, a in sorted(B.items()): print(f'  {edges[j]:.2f}-{edges[j + 1]:.2f} | {a[0]:4} {a[1] / a[0]:.3f} {a[2] / a[1]:.2f} {a[3] / a[1]:.2f} {a[4] / a[1]:.2f} {a[5] / a[1]:.2f} | {a[6] / a[0]:.4f}')
for s in (('nb', 'mj'), ('no',)):
    for sp in ('Blood', 'Brewmaster'): table(s, sp)

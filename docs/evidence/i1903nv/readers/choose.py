"""choose.py: the capacity choice of every recorded decision replayed with the base's projection and the tree's: the packs in route order until one fails, with the party's model, cooldowns and haste as the decision had them.
The packs and their places come from i1903nl/readers/choose.py's `units`. Left out: patrols, the set search, the healer's mana, the trimmed stand."""
import collections as C, math, re, sys, replay as R
from pathlib import Path
src = (R.TREE / 'docs/evidence/i1903nl/readers/choose.py').read_text().split("KY=", 1)[1].split("hp=lambda", 1)[0]; exec("KY=" + src)
base, tree = R.lib('base', '88ea960363c'), R.lib('tree')
if len(sys.argv) > 1: tree.constants(*map(float, sys.argv[1].split(',')), .5, 1.0)
def chance(L, f, U, bes):
    k = R.mult(f['level']) / R.mult(24); T = []; at = 0.0; prev = None
    for key, sp in U:
        c = SP[sp[0]][1:]
        if prev or bes: at += max(0.0, (math.dist(prev, c) if prev else 40) - 25) / 8
        prev = c
        for s in sp:
            e = SP[s][0]
            if e in R.SEED: T.append([R.HP.get(e, 25e6) * k, e, *(x * k for x in R.SEED[e]), at, 0.0, 0.0])
    x, o = R.project(L, f, bes + T, cut=False); return x if o[2] > 0 else 1.0, o
def choose(L, f, U, bes):
    lim = .20 if bes else .25; got = 0; size = 0
    for i in range(len(U)):
        n = sum(len(u[1]) for u in U[:i + 1])
        if bes and i and len(bes) + n > 24: break
        if chance(L, f, U[:i + 1], bes)[0] > lim * f['d']['scale'] and i: break
        got = i + 1; size = n
    return size, chance(L, f, U[:got], bes)[0]
if __name__ == '__main__':
    F = R.load('no', 'nb', 'mj'); R.health(F); G = C.defaultdict(list); shown = []
    for f in F:
        if f['o'].get('free') or f['spec'] != 'Blood': continue
        u = units(f)
        if not u: continue
        U, T = u; bes = [t[:6] + [1.0, 0.0] for t in R.targets(f) if t[6]] if f['d']['beside'] else []
        b, n = choose(base, f, U, bes), choose(tree, f, U, bes); tot = sum(len(x[1]) for x in U); rec = sum(len(q) for k, q in U if k in T); up = f['d']['burst_ready'] >= .6 or f['d']['lust']
        G['no' if f['src'] == 'no' else 'nb+mj', f['level'], 'beside a fight' if bes else 'alone'].append((rec, b[0], n[0], tot)); G['no' if f['src'] == 'no' else 'nb+mj', f['level'], 'cooldowns ' + ('ready' if up else 'not ready')].append((rec, b[0], n[0], tot))
        if f['src'] == 'no': shown.append(f"+{f['level']} {f['group'][-1]} {f['at']:5.0f} s beside {len(bes):2} | route's {tot:2} | server {rec:2} {f['d']['proj_death_chance']:.2f} | base {b[0]:2} {b[1]:.2f} | tree {n[0]:2} {n[1]:.2f}")
    print('set, level | decisions | mean creatures a decision: recorded, base, tree, the route gather whole | median base, tree')
    med = lambda v: sorted(v)[len(v) // 2]
    for k, v in sorted(G.items()): print(*k, '|', len(v), '| %.1f %.1f %.1f %.1f' % tuple(sum(x[i] for x in v) / len(v) for i in range(4)), '|', med([x[1] for x in v]), med([x[2] for x in v]))
    print('\n'.join(['', 'every decision of the set no'] + shown))

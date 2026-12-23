"""choose.py: the choice of every recorded decision of a Blood tank replayed with the head's projection and this tree's: the packs in route order until one is refused, with the party's model, cooldowns and haste as the decision had them.
Left out, as in i1903nv: patrols, the search for a set without one pack, the healer's mana, the trimmed stand."""
import facts as X, units as U, collections as C, math, json, sqlite3, sys
R = X.R; AT = {}
for s in ('no', 'nb', 'mj'):
    c = sqlite3.connect(f'file:{X.B.W}/raw/{s}.sqlite?mode=ro', uri=True)
    for t, p in c.execute("select t,payload from event where run_id=3 and feature='pull' and type='capacity'"):
        p = json.loads(p)
        if p['result'] == 'decide': AT[s, p['group'], p['seq']] = t
def chance(L, f, P, bes):
    k = R.mult(f['level']) / R.mult(24); T = []; at = 0.0; prev = None
    for key, sp in P:
        c = U.SP[sp[0]][1:]
        if prev or bes: at += max(0.0, (math.dist(prev, c) if prev else 40) - 30) / 8
        prev = c
        T += [[R.HP.get(U.SP[s][0], 25e6) * k, U.SP[s][0], *(x * k for x in R.SEED[U.SP[s][0]]), at, 0.0, 0.0] for s in sp if U.SP[s][0] in R.SEED]
    x, o = X.project(L, f, bes + T, cut=False, t=AT.get((f['src'], f['group'], f['seq'])), packs=len(P)); return (x if o[2] > 0 else 1.0), o
def choose(L, f, P, bes):
    lim = (.20 if bes else .25) * f['d']['scale']; got = 0; last = None
    for i in range(len(P)):
        n = sum(len(u[1]) for u in P[:i + 1])
        if bes and i and len(bes) + n > 24: last = ('size', 0); break
        x, o = chance(L, f, P[:i + 1], bes)
        if x > lim and i: last = (P[i][0], x, o[0] / max(1e-9, o[0] + o[1])); break
        got = i + 1
    return sum(len(u[1]) for u in P[:got]), chance(L, f, P[:got], bes)[0], last
if __name__ == '__main__':
    F = R.load('no', 'nb', 'mj'); R.health(F); head, tree = X.lib('head', X.HEAD), X.lib('tree'); G = C.defaultdict(list); shown = []
    for f in F:
        if f['o'].get('free') or f['spec'] != 'Blood': continue
        u = U.units(f)
        if not u: continue
        P, T = u; bes = [t[:6] + [1.0, 0.0] for t in R.targets(f) if t[6]] if f['d']['beside'] else []; a, b = choose(head, f, P, bes), choose(tree, f, P, bes); tot = sum(len(x[1]) for x in P); rec = sum(len(q) for k, q in P if k in T)
        for k in ('beside a fight' if bes else 'alone', 'all'): G['no' if f['src'] == 'no' else 'nb+mj', f['level'], k].append((rec, a[0], b[0], tot, a[1], b[1]))
        if a[0] != b[0] or f['src'] == 'no': shown.append(f"{'*' if a[0] != b[0] else ' '} {f['src']} +{f['level']} {f['group'][-1]} {f['at']:5.0f} s beside {len(bes):2} | route's {tot:2} | server {rec:2} {f['d']['proj_death_chance']:.2f} | head {a[0]:2} {a[1]:.2f} | tree {b[0]:2} {b[1]:.2f} | the tree refuses {b[2] and b[2][0]} {'%.2f, the tank %.0f %% of it' % (b[2][1], 100 * b[2][2]) if b[2] and len(b[2]) > 2 else ''}")
    print('set, level | decisions | mean creatures a decision: recorded, head, tree, the route gather whole | mean chance head, tree')
    for k, v in sorted(G.items()): print(*k, '|', len(v), '| %.1f %.1f %.1f %.1f | %.2f %.2f' % tuple(sum(x[i] for x in v) / len(v) for i in range(6)))
    print('\n'.join(['', 'every decision of the set no, and those of nb and mj that change (*)'] + shown))

"""others_reach_fit.py (runs on a tree with others_reach.patch applied, which this branch does not hold): the likelihood of the recorded first deaths of a member beside the tank under forms of the others' reach (top, slope, floor): the constant of the chance as the code has it, and refitted on one set and tried on the other."""
import facts as X, math
R = X.R; A = {'nb+mj': [f for f in R.load('nb', 'mj') if R.judged(f)], 'no': [f for f in R.load('no') if R.judged(f)]}; R.health(sum(A.values(), []))
def sums(L, F):
    L.constants(1, 1, .5, 1.0); out = []
    for f in F: o = X.project(L, f)[1]; out.append((min(o[1], 1e3), bool(f['deaths']) and f['deaths'][0][1] in 'dh', f['level'], min(o[0], 1e3), bool(f['deaths']) and f['deaths'][0][1] == 't'))
    return out
ll = lambda X_, k: sum((math.log(max(1e-9, 1 - math.exp(-k * max(x[0], 1e-9)))) if x[1] else -k * x[0]) for x in X_)
best = lambda X_: max((k / 10 for k in range(5, 200)), key=lambda k: ll(X_, k))
exp = lambda X_, k: sum(1 - math.exp(-k * x[0]) for x in X_)
def show(name, L):
    V = {k: sums(L, F) for k, F in A.items()}; Y = V['nb+mj'] + V['no']; r = [f"7.75 kept: ll nb+mj {ll(V['nb+mj'], 7.75):.1f}, no {ll(V['no'], 7.75):.1f}, expected {exp(V['nb+mj'], 7.75):.1f} and {exp(V['no'], 7.75):.1f} of {sum(x[1] for x in V['nb+mj'])} and {sum(x[1] for x in V['no'])}"]
    for a, b in (('nb+mj', 'no'), ('no', 'nb+mj')): k = best(V[a]); r.append(f'fit {a} {k:.1f}: ll on {b} {ll(V[b], k):.1f}')
    k = best(Y); r.append(f"both {k:.1f}: ll {ll(Y, k):.1f}, +20 expected {exp([x for x in Y if x[2] == 20], k):.1f} of {sum(x[1] for x in Y if x[2] == 20)}, +24 {exp([x for x in Y if x[2] == 24], k):.1f} of {sum(x[1] for x in Y if x[2] == 24)}"); print(f'{name:24} | ' + ' | '.join(r), flush=True); return k
if __name__ == '__main__':
    show('head', X.lib('head', X.HEAD)); src = (R.SRC / 'BotGatherProjection.h').read_text()
    for t, s, f in ((1, 0, 1), (1.25, 8.5, .6), (1.25, 8.5, .45), (1.3, 10, .5), (1.2, 7, .6), (1.4, 14, .5)):
        show(f'top {t} slope {s} floor {f}', X.lib(f't{t}s{s}f{f}', sub=[('OTHER_REACH_TOP = 1.25', f'OTHER_REACH_TOP = {t}'), ('OTHER_REACH_SLOPE = 8.5', f'OTHER_REACH_SLOPE = {s}'), ('OTHER_REACH_FLOOR = 0.6', f'OTHER_REACH_FLOOR = {f}')]))

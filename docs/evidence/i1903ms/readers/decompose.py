"""decompose.py: the sum of the chances' exponents (expected deaths before the exponential) of the Blood keys' gathers over the seconds they had, one term at a time set to what was measured, on the creatures as they came; then
the server's own decisions the replay reproduces within 0.10, the same terms, whole fights."""
import collections as C, copy, replay as R, decided as X, terms as M
base, tree = R.libs(); base.cut_at.argtypes = [R.D]; H, K = R.OLD['HEALER']['Blood'], R.OLD['KIT']['Blood']; BH, BK = R.OLD['HEALER']['Brewmaster'], R.OLD['KIT']['Brewmaster']
TERMS = (('as projected', {}, {}, {}), ("the striker's row 80k of 104k", {'SEED': {241816: (78086, 80000)}}, {'rows': {241816: (78086, 80000)}}, {}),
    ('the scatter 1.22 of 1.59', {'HEALER': {'Blood': (H[0], H[1], 1.22)}}, {}, {'other_spread': 1.22}), ('the loss that reaches the others .56 of .64', {'HEALER': {'Blood': (H[0], .56, H[2])}}, {}, {'other_reach': .56}),
    ("the tank's kit", {'KIT': {'Blood': (.55, .22, .28, .020, 0, 1.15)}}, {}, {'tank_reach': .22, 'tank_spread': 1.15, 'tank_heal_taken': .28, 'tank_heal_dealt': .020}),
    ('the kill 10 percent sooner', {'D1': 1.1}, {}, {'D1': 1.1}), ('the healing twice', {'HEALER': {'Blood': (2 * H[0], H[1], H[2])}}, {}, {'HEAL': 2}), ('no patrol', None, {'joins': False}, {}))
J = [f for f in R.F if f['src'] == 'mj' and f['spec'] == 'Blood' and R.judged(f)]
def fights(over):
    save = {n: dict(getattr(R, n)) for n in ('KIT', 'HEALER', 'SEED')}; tot = C.Counter(); mul = over.get('D1', 1)
    for n in save: getattr(R, n).update(over.get(n, {}))
    for f in J:
        g = f
        if mul != 1: g = dict(f); g['d'] = dict(f['d']); g['d']['d1'] *= mul
        base.cut_at(float(min([d[0] for d in f['deaths']] + [len(f['t_raw'])]))); o = R.project(base, g, kit=R.KIT['Blood'])[1]; tot[f['level'], 't'] += o[0]; tot[f['level'], 'o'] += o[1]
    for n, v in save.items(): getattr(R, n).clear(); getattr(R, n).update(v)
    base.cut_at(1e9); return tot
def asked(f, k, o):
    o = dict(o); d = f['d']
    if 'D1' in o: o['d1'] = d['d1'] * o.pop('D1')
    if 'HEAL' in o: o['party_heal'] = d['party_heal'] * o.pop('HEAL')
    return X.chance(base, f, **k, **o)[0]
Q = [f for f in J if not X.parts(f)[3] and abs(asked(f, {}, {}) - f['d']['proj_death_chance']) <= .10]; E = [f for f in Q if f['level'] == 24 and f['d']['route_pulls'] in ('2.0', '3.0')]
if __name__ == '__main__':
    m = C.Counter()
    for f in J: x = M.meas(f); m[f['level'], 't'] += 1.6 * x['t']; m[f['level'], 'o'] += 12 * x['o']
    print(f'{len(J)} gathers over the seconds they had, deaths', sum(R.died(f) for f in J), f'| {len(Q)} decisions reproduced, whole fights | the +24 pulls 2 and 3 ({len(E)}), mean chance')
    print('measured loss beyond the healing, same constants | ' + ' '.join(f'+{l} {s} {m[l, s]:.2f}' for l in (20, 24) for s in 'to'))
    for n, a, k, o in TERMS:
        t = fights(a) if a is not None else None; q = [asked(f, k, o) for f in Q]; e = [asked(f, k, o) for f in E]
        print(n, '|', '-' if t is None else ' '.join(f'+{l} {s} {t[l, s]:.2f}' for l in (20, 24) for s in 'to') + f' sum {sum(t.values()):.2f}', '|', f'{sum(q):.2f}', '|', f'{sum(e) / max(1, len(e)):.2f}')

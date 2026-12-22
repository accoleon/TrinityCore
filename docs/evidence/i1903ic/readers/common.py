"""The bellows of a recorded pull (`extract.py`'s pickle)."""
import pickle, statistics as st, collections as C
BELLOW = {1234681, 1235125}
MAJOR = {'Resto': {'Astral': 90}, 'Arms': {'DbtS': 89}, 'Outlaw': {'Feint': 15, 'Evasion': 120, 'Cloak': 120}, 'Feral': {'Barkskin': 60, 'SurvInst': 180, 'FrenzReg': 30}, 'Brew': {'FortBrew': 116}}
BIG = {'Resto': ['Astral'], 'Arms': ['DbtS'], 'Outlaw': ['Feint'], 'Feral': ['Barkskin', 'SurvInst'], 'Brew': ['FortBrew']}
def load(f): return pickle.load(open(f, 'rb'))
def dedupe(L, gap=3):
    out = []
    for e in L:
        if not any(e[1:3] == o[1:3] and e[0] - o[0] < gap for o in out[-12:]): out.append(e)
    return out
def bellows(P):
    B = []
    for e in P['taken']:
        if e[2] in BELLOW and e[10] == 'spell' and (not B or e[0] - B[-1]['t'] > 15): B.append({'t': e[0], 'hits': {}})
        if B and e[2] in BELLOW and e[10] == 'spell' and e[0] - B[-1]['t'] < 1.5: B[-1]['hits'].setdefault(e[1], e)
    raid = dedupe(P['raid']); own = dedupe(P['own'])
    for b in B:
        t = b['t']; b['n'] = round((t - 8) / 40.1) + 1; m = b['m'] = {}
        dead = {s for x, s, _ in P['died'] if x < t - .3}; b['dead_before'] = len(dead)
        b['raid'] = [(n, round(x - t, 1), s) for x, s, n, _ in raid if t - 9 <= x <= t + 3]
        for s, h in b['hits'].items():
            W = [e for e in P['taken'] if e[1] == s]
            after = [e for e in W if t - .3 <= e[0] <= t + 10]
            last = {n: max((x for x, z, k in own if z == s and k == n and x <= t + .1), default=None) for n in MAJOR[s]}
            m[s] = dict(before=(h[7] + h[6]) / h[8], max=h[8], hit_orig=h[3] / h[8], hit_taken=h[6] / h[8], hit_abs=h[5] / h[8],
                bellow=sum(e[6] for e in after if e[2] in BELLOW) / h[8], bellow_orig=sum(e[3] for e in after if e[2] in BELLOW) / h[8],
                other=sum(e[6] for e in after if e[2] not in BELLOW) / h[8],
                lasting=sum(e[6] for e in W if t - 6 <= e[0] < t - .2 and e[10] != 'melee' and e[2]) / h[8] / 6,
                low=min([e[7] / e[8] for e in after] or [1]), died=any(z == s and t - .3 <= x <= t + 9 for x, z, _ in P['died']),
                stands={n: last[n] is not None and t - last[n] < 8 for n in last},
                ready={n: last[n] is None or t - last[n] >= MAJOR[s][n] - .5 for n in last})
    return [b for b in B if b['n'] >= 1]

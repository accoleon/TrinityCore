"""decided.py: every decision of the wave asked again with what the server had then: the entries of its route pulls, the creatures it was brought to, the ones that may join with their
chances, the party's learned model. `chance(L, f, ...)` with one term at a time replaced; the stored chance beside it shows how near the replay comes."""
import collections as C, copy, json, sqlite3, sys
import replay as R
from fights import W
D = R.D
COMP = {}
def comps():
    c = sqlite3.connect(f'file:{W}/raw/mj.sqlite?mode=ro', uri=True); n = C.defaultdict(C.Counter)
    for (p,) in c.execute("select payload from event where run_id=3 and feature='pull' and type='capacity'"):
        for x in (json.loads(p).get('refused') or '').split():
            a = x.split(':'); r = json.loads(p); n[a[0]][tuple(sorted(map(int, a[1].split(','))))] += 1
    m = {k: max(v, key=len) for k, v in n.items()}
    for (p,) in c.execute("select payload from event where run_id=3 and feature='pull' and type='engaged'"): pass
    return m
COMP = comps()
# the pulls no decision refused, from the route and the spawns
_w = {}; _sp = {l.split('\t')[0]: int(l.split('\t')[1]) for l in open(R.TREE / 'docs/evidence/i1903ky/spawns.tsv') if l[0].isdigit()}
import re
for l in open(R.TREE / 'docs/evidence/i1903ky/guides/den-of-nalorakk.guide'):
    if m := re.match(r'route keystone/blood (\d+) spawn ([\d,]+)', l): _w.setdefault(m[1] + '.0', tuple(_sp[s] for s in m[2].split(',') if s in _sp))
for a, b in _w.items(): COMP.setdefault(a, b)
GAIN = .5
def parts(f):
    """the creatures: (pack, beside, joiners [(chance, together, creature)])"""
    d = f['d']; k = R.mult(f['level']) / R.mult(24); hp = lambda e: (R.HP.get((False, e)) or R.HP.get((True, e)) or 25e6) * k
    tr = lambda e: (R.SEED[e][0] * k, R.SEED[e][1] * k); pulls = d['route_pulls'].split(','); draw = d['proj_draw_s']; pack = []; miss = 0
    for i, p in enumerate(pulls):
        at = max(0.0, draw - 4) * i / max(1, len(pulls) - 1) if draw > 13.01 else 0.0
        if p not in COMP: miss += 1; continue
        for e in COMP[p]:
            if e in R.SEED: pack.append((hp(e), e, *tr(e), at, 0.0))
    b = sorted((l for l in f['life'].values() if l[2] in R.SEED and l[0] < 0), key=lambda l: -l[1])[:d['beside']]
    bes = [(min(l[3], hp(l[2])) if l[4] else hp(l[2]), l[2], *tr(l[2]), 0.0, 1.0) for l in b]
    j = []; g = {}
    for x in filter(None, d['patrols'].split(',')):
        sp, e, s, ch = x.split(':'); e = int(e)
        if e in R.SEED: j.append((int(ch) / 100, (s, ch), (hp(e), e, *tr(e), float(s), 0.0)))
    return pack, bes, j, miss
def params(f, **o):
    d = dict(f['d']); d.update(o); mh = f['maxhp'].get('t', 1.5e6); pools = [mh] + [v[2] or 1.0e6 for m, v in f['by'].items() if m[0] != 't']
    b = [1.0, mh, d['tank_reach'], 1.0, d['tank_heal_taken'], d['tank_heal_dealt'], d['tank_heal_health'], d['tank_spread'], 0.0]
    for q in pools[1:]: b += [0.0, q, d['other_reach'] / 4, d['other_own'], 0, 0, 0, d['other_spread'], 0]
    k = R.mult(f['level']) / R.mult(24)
    return b, [d['proj_draw_s'], d['d1'], d['aoe_exp'], float(d['lust']), GAIN, d['burst_ready'], d['party_heal'], 0.0, k]
def ask(L, T, b, p):
    o = (D * 5)(); a = lambda v: (D * len(v))(*v); t = [y for x in T for y in x]
    return L.project(len(T), a(t), len(b) // 9, a(b), a(p), o), list(o)
def chance(L, f, joins=True, rows=None, **o):
    pack, bes, j, miss = parts(f); fix = lambda x: (x[0], x[1], *( [v * R.mult(f['level']) / R.mult(24) for v in rows[x[1]]] if rows and x[1] in rows else x[2:4]), *x[4:])
    T = [fix(x) for x in pack + bes]; b, p = params(f, **o); groups = sorted({(x[0], x[1]) for x in j}, key=lambda x: abs(x[0] - .5)) if joins else []; groups = groups[:3]; tot = 0.0; best = None
    for m in range(1 << len(groups)):
        w = 1.0; X = list(T)
        for i, g in enumerate(groups):
            w *= g[0] if m >> i & 1 else 1 - g[0]
            if m >> i & 1: X += [fix(x[2]) for x in j if (x[0], x[1]) == g]
        if w > 0: r, o2 = ask(L, sorted(X, key=lambda x: x[4]), b, p); tot += w * r
    return tot, o2
def learned(f):
    """the decision's learned model with the tree's rows as its start"""
    d = f['d']; b = f['spec'] == 'Blood'; o, n = R.OLD['HEALER'][f['spec']], R.NEW['HEALER'][f['spec']]
    out = dict(other_reach=d['other_reach'] * (1.09 if b else n[1] / o[1]), other_spread=n[2])
    if b: out.update(tank_reach=min(d['tank_reach'], .22), tank_spread=1.15, tank_heal_taken=d['tank_heal_taken'] * .28 / .31, tank_heal_dealt=.020)
    return out
TREE = {241816: (78086, 80000)}
if __name__ == '__main__':
    base, tree = R.libs(); near = []; tot = [0.0] * 3; print('party key at s | route pulls | creatures + beside | stored, replayed | rows of the tree | and no patrol where the plan found a clear place | limit | died')
    for f in R.F:
        if f['src'] != 'mj' or f['spec'] != 'Blood' or f['boss']: continue
        d = f['d']; pack, bes, j, miss = parts(f)
        if miss: continue
        a = chance(base, f)[0]; b = chance(base, f, rows=TREE, **learned(f))[0]; spirit = d['beside'] and any(x[2][1] == 245855 for x in j); c = chance(base, f, joins=not spirit, rows=TREE, **learned(f))[0]; near.append(abs(a - d['proj_death_chance'])); tot = [x + y for x, y in zip(tot, (d['proj_death_chance'], a, b))]
        print(f['group'][-2:], f['level'], round(f['at']), '|', d['route_pulls'], '|', len(pack), '+', len(bes), '| %.2f %.2f | %.2f | %.2f | %.2f' % (d['proj_death_chance'], a, b, c, d['max_death_chance']), '|', len(f['deaths']))
    near.sort(); print(len(near), 'decisions: the replay is off the stored chance by', round(near[len(near) // 2], 3), 'at the median; sums stored, replayed, tree', [round(x, 1) for x in tot])

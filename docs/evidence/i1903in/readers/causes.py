"""causes.py SETS: every gather (first and later, no boss fight) with a death: what took the first dead member's health in the last 8 s, the largest Matriarch swing over its base in the last 6 s, the victim's distance from the tank,
the tank alive or not, what was ready; one cause each by the rules in `cause`. Then the same counts for the gathers without a death."""
import sys, math
from lib import *
BASE = {20: 650, 24: 940}
SPELL = {1238725: 'Feast of Misery', 1241464: 'Glacial Tomb', 1240280: 'Pulverize', 1239871: 'Glacial Revenant 1239871', 1296519: 'Terra Rumbler 1296519', 1241214: 'Tender bolt 1241214', 1238439: 'Striker channel', 1252825: 'Harsh Winds', 0: 'swing', 124255: 'Stagger'}
def enraged(g, a, z):
    return [(r[0], r[2], r[1], (r[5] + r[6]) / 1e3 / BASE[g['lv']], r[5] / r[8]) for r in g['f']['T'].span(a, z) if r[3] == 241808 and r[4] == 0 and r[11] and r[1] == 'Brew']
def shares(f, m, a, z):
    c = collections.Counter()
    for r in f['T'].span(a, z):
        if r[1] == m: c[r[3], r[4]] += r[5] / r[8]
    return c
def dist(f, m, t):
    a, b = f['POS'][m].at(t), f['POS']['Brew'].at(t); return math.dist(a[2:], b[2:]) if a and b else 0
def cause(g):
    f = g['f']; t, v, k = g['deaths'][0]; e = enraged(g, t - 6, t + .1); c = shares(f, v, t - 8, t + .05); tot = sum(c.values()) or 1; stg = [r[2] for r in f['stagger'] if r[0] <= t]
    top = max((x[3] for x in e), default=0); mat = c[241808, 0] / tot; feast = sum(shares(f, m, t - 12, t)[245855, 1238725] for m in f['N'].values())
    avatar = sum(y for (en, sp), y in c.items() if en == 241869) / tot; wind = sum(y for (en, sp), y in c.items() if sp == 1252825) / tot; d = dist(f, v, t - 1)
    if wind > .3 or sum(y for m in f['N'].values() for (en, sp), y in shares(f, m, t - 12, t).items() if sp == 1252825) > .6: w = 'wind'
    elif v == 'Brew' and top >= 1.8 and mat > .2: w = 'enraged Matriarch'
    elif v != 'Brew' and mat > .5: w = 'enraged Matriarch' if top >= 1.8 else 'Matriarch on a member'
    elif feast >= 1.5: w = 'Feast of Misery'
    elif any(x[2] == 241869 for x in g['met'].values()): w = 'Avatar pack'
    elif v != 'Brew' and d > 35: w = 'member far from the tank'
    elif v == 'Brew': w = 'tank, other'
    else: w = 'member, other'
    return w, dict(top=top, mat=mat, feast=feast, avatar=avatar, d=d, share=[(NAME.get(a, a), SPELL.get(b, b), round(y * 100)) for (a, b), y in c.most_common(3)])
if __name__ == '__main__':
    T = collections.defaultdict(collections.Counter); L = collections.defaultdict(collections.Counter)
    for g in G(*sys.argv[1].split(',')):
        if g['boss'] or not g['met']: continue
        tag = 'first' if g['i'] == 0 else 'later'; sz = '1-8' if len(g['met']) <= 8 else '9-12' if len(g['met']) <= 12 else '13+'; T['n'][tag, sz] += 1
        if not g['deaths']: continue
        w, x = cause(g); T['d'][tag, sz] += 1; T['w'][tag, sz] += g['wipe']; L[w][g['set'], g['lv'], tag] += 1; T['c'][w] += 1; T['cw'][w] += g['wipe']
        r = [CD[s][1] for s in CD if CD[s][2] == 'group' and not left(g['f'], s, g['deaths'][0][0])]
        print(f"{g['set']} {g['s']} +{g['lv']} #{g['i']} pulls {g['pulls']} n {g['n']}+{g['beside']} met {len(g['met'])} | {g['deaths'][0][1]} stand+{g['deaths'][0][0]-g['stand']:.0f} dead {len({m for _, m, _ in g['deaths']})}{' WIPE' if g['wipe'] else ''} | {w} | Matriarch swing x{x['top']:.1f} share {x['mat']:.0%} feast {x['feast']:.1f} yd {x['d']:.0f} {x['share']} | ready at death {r}")
    print(); print({k: dict(v) for k, v in T.items()})
    for w, v in sorted(L.items(), key=lambda x: -sum(x[1].values())): print(w, sum(v.values()), 'wipes', T['cw'][w], dict(v))

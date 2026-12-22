"""lib.py: the gathers of the extracted parties (streams.py). G(sets) -> one dict a gather; a gather is a `decide` row whose creatures were fought; a death belongs to the latest gather that had begun."""
import bisect, collections, math, pickle, re, statistics as st
from pathlib import Path
W = Path('/home/accoleon/wowmidnight-runtime/scratch-i1903in'); ROLE = dict(Brew='t', Resto='h', Feral='d', Arms='d', Outlaw='d')
NAME = {241808:'Matriarch',241809:'Yearling',241813:'Gatherer',241814:'Tender',241816:'Striker',245855:'Spirit',245567:'Effigy',245752:'Striker2'}
FILES = dict(p5='p5-2', p6='p6-5', ie='ie-3', ii='ii-5', im='im-2', hx6='hx-6', hx8='hx-8', ib3='ib-3', ib4='ib-4', hu4='hu-4', hu5='hu-5', chk='chk-3', w1='w1-5', w2='w2-7')
# spell: (member, name, group)
CD = {2825:('Resto','Bloodlust','lust'),108280:('Resto','HTT','group'),98008:('Resto','SLT','group'),97462:('Arms','Rally','group'),114052:('Resto','Ascend','group'),
 108271:('Resto','AstralShift','own'),22812:('Feral','Barkskin','own'),118038:('Arms','DieByTheSword','own'),5277:('Outlaw','Evasion','own'),31224:('Outlaw','Cloak','own'),
 115203:('Brew','FortBrew','tank'),322109:('Brew','TouchOfDeath','tank'),132578:('Brew','Niuzao','tank'),115399:('Brew','BlackOx','tank'),
 102543:('Feral','Incarnation','burst'),107574:('Arms','Avatar','burst'),446035:('Arms','Bladestorm','burst'),13750:('Outlaw','AdrenalineRush','burst'),51690:('Outlaw','KillingSpree','burst'),
 192058:('Resto','Capacitor','stop'),119381:('Brew','LegSweep','stop'),46968:('Arms','Shockwave','stop')}
def load(k): return pickle.load(open(W / f'pk/{FILES[k]}.pkl', 'rb'))
def q(v, *p): v = sorted(v); return [v[min(len(v) - 1, int(x * len(v)))] for x in p] if v else [float('nan')] * len(p)
def med(v): v = [x for x in v if x is not None]; return st.median(v) if v else float('nan')
class Series:
    def __init__(s, rows): s.t = [r[0] for r in rows]; s.r = rows
    def at(s, t): i = bisect.bisect_right(s.t, t); return s.r[i - 1] if i else None
    def span(s, a, b): return s.r[bisect.bisect_left(s.t, a):bisect.bisect_right(s.t, b)]
def index(f):
    f['HP'] = {m: Series([r for r in f['hp'] if r[1] == m]) for m in f['N'].values()}; f['POS'] = {m: Series([r for r in f['pos'] if r[1] == m]) for m in f['N'].values()}
    f['D'] = Series(f['done']); f['T'] = Series(f['taken']); f['H'] = Series(f['heals']); f['C'] = collections.defaultdict(list)
    for s, m, sp, cd in f['casts']:
        v = f['C'][sp]
        if not v or s - v[-1] > 3: v.append(s)
    for s, m, d in f['gcd']:    # Spirit Link Totem has no verified cast row
        if d['spell'] == 98008 and (not f['C'][98008] or s - f['C'][98008][-1] > 3): f['C'][98008].append(s)
    f['LIFE'] = {m: sorted([(s, 0) for s, x, *_ in f['deaths'] if x == m] + [(s, 1) for s, x, *_ in f['revives'] if x == m]) for m in f['N'].values()}
    return f
def alive(f, m, t): v = [a for s, a in f['LIFE'][m] if s <= t]; return not v or v[-1] == 1
def hp(f, m, t):
    if not alive(f, m, t): return 0.0
    r = f['HP'][m].at(t); return 100.0 * r[2] / r[3] if r else 100.0
CDS = {}
def cooldowns(P):
    """each tracked spell's cooldown: the tenth percentile of the seconds between two uses"""
    for sp in CD:
        v = [b - a for f in P for a, b in zip(f['C'].get(sp, []), f['C'].get(sp, [])[1:])]
        CDS[sp] = q(v, .1)[0] if len(v) >= 8 else {2825:300}.get(sp, 180)
    return CDS
def left(f, sp, t): v = [x for x in f['C'].get(sp, []) if x <= t]; return max(0.0, v[-1] + CDS[sp] - t) if v else 0.0
def gathers(f):
    dec = [(t, d) for t, d in f['cap'] if d['result'] == 'decide']; dec = [y for i, y in enumerate(dec) if i + 1 == len(dec) or dec[i + 1][0] - y[0] > 3]; out = []
    for i, (t, d) in enumerate(dec):
        nxt = dec[i + 1][0] if i + 1 < len(dec) else 1e9; o = next(((a, b) for a, b in f['cap'] if a > t and b['result'] == 'outcome' and b.get('seq') == d.get('seq')), None)
        # the creatures of the plan are not named: the first contact is the outcome's, else the first strike on or by a creature after the choice that no fight of before holds
        if o and o[1].get('fight_s'): t0 = o[0] - o[1]['fight_s']
        else:
            old = {r[2] for r in f['D'].span(t - 15, t)} | {r[2] for r in f['T'].span(t - 15, t)}; r = next((r for r in f['T'].span(t, min(nxt, t + 90)) + f['D'].span(t, min(nxt, t + 90)) if r[2] and r[2] not in old), None); t0 = r[0] if r else None
        if t0 is None: continue
        t0 = max(t0, t); end = o[0] if o else min(nxt, max([r[0] for r in f['T'].span(t0, t0 + 400)] or [t0]))
        out.append(dict(f=f, set=f['key'], s=f['s'], lv=f['lv'], i=len(out), td=t, t0=t0, te=end, d=d, o=o[1] if o else {}, pulls=sorted({int(x.split('.')[0]) for x in d['route_pulls'].split(',') if x}), n=d['chosen'], beside=d.get('beside') or 0, chance=d.get('proj_death_chance')))
    for a, g in enumerate(out):
        g['next'] = out[a + 1]['t0'] if a + 1 < len(out) else 1e9
        g['stand'] = g['t0'] + g['o']['draw_s'] if (g['o'].get('draw_s') or -1) >= 0 else next((t for t, d in f['chain'] if d['result'] == 'stand' and g['td'] <= t <= min(g['te'] + 1, g['next'])), g['t0'] + 5)
        lim = min(g['next'], g['te'] + 15); g['deaths'] = [(t, m, k) for t, m, k, *_ in f['deaths'] if g['t0'] <= t < lim]; g['wipe'] = any(g['t0'] <= t < lim + 15 and t < g['next'] for t, _ in f['wipes'])
        g['boss'] = next((e[0] for e in f['enc'] if e[1] < (g['deaths'][0][0] if g['deaths'] else g['te']) and (e[2] or 1e9) > g['t0']), None)
        # met: the creatures that hit or were struck between the first contact and the end (or the first death)
        life = {}
        for t, m, u, e, amt, *r in f['D'].span(g['t0'] - .5, min(g['te'], lim)): x = life.setdefault(u, [t, t, e, 0, False]); x[1] = t; x[3] += amt; x[4] |= r[0]
        for t, m, u, e, sp, amt, *_ in f['T'].span(g['t0'] - .5, min(g['te'], lim)):
            if u.startswith(('Creature', 'Vehicle')): x = life.setdefault(u, [t, t, e, 0, False]); x[1] = max(x[1], t)
        g['life'] = life; big = {u: x for u, x in life.items() if x[2] != 245567 and x[2] in NAME or x[3] > 2e6 and x[2] != 245567}; g['met'] = big
        g['old'] = [u for u in big if any(r[2] == u for r in f['D'].span(g['td'] - 12, g['t0'] - 1))]
    return out
def G(*sets):
    P = [index(f) for k in sets for f in load(k)]; cooldowns(P); return [g for f in P for g in gathers(f)]

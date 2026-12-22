"""The seconds from the key start to the end of route pull 12, simulated over the party's learned values: one gather after another as
i1903dd played it, with the merged gather size and leftover rules, and with variants of the overlap rule of this branch
(the code asks the first two route pulls from 5 s after the last pack arrived). late: seconds the pack is fought before the first ask instead, for
a tank that holds every creature later than that; `one ask in ten` lets each ask succeed one time in ten.

usage: (cd ../i1903dt && python3 ../i1903ex/overlap_sim.py [--trace] [--samples N])

project() is a Python copy of BotGatherCapacity.cpp ProjectFight, extended by what the overlap asks: creatures at the health they have, a
second at which the next pack arrives and the members' health as it is. The fight itself is stepped at the measured rates (no KILL_MARGIN).
d1, the exponent, the reach shares, the healing and the draw are drawn from the deciles i1903dd run 5 learned. The Spirit of route pull 7 walks
into the first fight 45 s after it began, as in the archive. Assumed: straight walks at 8.1 yd/s, no death, no wipe, no cooldown use."""
import math, os, random, statistics as st, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../i1903dt'))
_a, sys.argv = sys.argv, sys.argv[:1]
from proj import HP, H, G, T, S, UN, RT, RO, SPK
from comp import sp, route, packs
sys.argv = _a
UN = dict(UN); UN[2] = [[G, G]]; UN[8] = [[T], [S]]
HPM = 1.4657e6; MARGIN = 1.5; YD_S = 8.1; SPIRIT_S = 45
IDS = {}
for n, l in route.items():
    if n <= 12:
        for k, p in enumerate(packs([x[0] for x in l])): IDS[(n, k)] = [(sp[i][0], sp[i][1], sp[i][2]) for i in p]
IDS[(2, 0)] = [c for k in list(IDS) if k[0] == 2 for c in IDS[k]]
for k in [k for k in IDS if k[0] == 2 and k[1]]: del IDS[k]
CEN = {u: (st.mean(c[1] for c in v), st.mean(c[2] for c in v)) for u, v in IDS.items()}
CHAIN = lambda u: 12 if u[0] <= 8 else 21 if u[0] >= 10 else 9
linked = lambda a, b: any(math.dist(p[1:], q[1:]) <= 10 for p in IDS[a] for q in IDS[b])


def rate(alive, m): return m['d1'] * max(1, len(alive)) ** m['a']


def project(cr, m, pools, draw):
    """cr: [entry, health, arrival s]; pools: tank, three dealers and the healer's health now; draw: seconds without damage. None: every member lives."""
    cr = [list(x) for x in cr]; pool = list(pools); t = 0.0
    while t < 450:
        if not any(h > 0 for _, h, _ in cr): return None
        al = [c for c in cr if c[1] > 0 and c[2] <= t]
        if al:
            rt = sum(RT[c[0]] for c in al) * m['rt']; ro = sum(RO[c[0]] for c in al) * m['ro'] / 4
            need = [rt * .35] + [ro * .54] * 4; tot = sum(need)
            for i in range(5): pool[i] = min(HPM, pool[i] + (m['cap'] - tot) * need[i] / tot * .5) if tot else pool[i]
            if pool[0] <= 2.4 * rt: return t, 't'
            e = max((c[0] for c in al), key=lambda e: SPK[e]); own = sum(RO[c[0]] for c in al if c[0] == e) * m['ro'] / 4
            if min(pool[1:]) <= SPK[e] + 5 * (ro - own): return t, 'd'
            if t >= draw: hit(al, rate(al, m) / MARGIN * .5)
        t += .5
    return t, 'k'


def hit(al, dmg):
    low = min(al, key=lambda c: c[1])
    for c in al: c[1] -= dmg * .7 / len(al)
    low[1] -= dmg * .3


def choose(left, head, m, fighting, pools, rule, spirit):
    pool_units = [u for u in left if CHAIN(u) == CHAIN(head)]
    def clos(s):
        s = set(s); g = True
        while g:
            g = False
            for u in pool_units:
                if u not in s and any(linked(u, v) for v in s): s.add(u); g = True
        return s
    if rule == 'old': cands = [clos(set(pool_units[:p]) | {head}) for p in range(1, 3)][:1] if head[0] != 1 else [clos({head} | {u for u in pool_units if u[0] == 2})]
    else: cands = [clos({head} | set(pool_units[:p])) for p in range(len(pool_units) + 1)]
    best = None
    for s in cands:
        cr = [[c[0], HP[c[0]], 0] for u in s for c in IDS[u]] + [[c[0], c[1], 0] for c in fighting]
        if spirit is not None and not any(c[0] == H for c in cr): cr.append([H, HP[H], spirit])
        ok = project(cr, m, pools, m['draw'] * MARGIN) is None
        if best is None or ok: best = s
        if not ok: break
    return best


def play(m, rule, overlap, leftover, trace=False, tank_draw=7.0, ahead=1, age=5.0, luck=1.0):
    rnd = random.Random(7); since = 0.0
    left = sorted(IDS); t = 16.0; pos = (4313, -5033); fighting = []; pools = [HPM] * 5; spirit_at = None; first = None
    idle = 0; low = 0; coming = None; log = []
    def spirit_left(): return max(0.0, SPIRIT_S - (t - first)) if first is not None and (7, 0) in left else SPIRIT_S if (7, 0) in left else None
    while left or fighting or coming:
        if first is not None and (7, 0) in left and t - first >= SPIRIT_S: left.remove((7, 0)); fighting.append([H, HP[H], 0])
        if coming and t >= coming[0]: fighting += [[c[0], HP[c[0]], 0] for u in coming[1] for c in IDS[u]]; pos = CEN[coming[1][0]] if coming[2] > 45 else pos; coming = None; since = t
        if left and not coming:
            head = next((u for u in left if u[0] != 7), left[0]); d = math.dist(pos, CEN[head]); go = not fighting
            if fighting and leftover:
                al = fighting; dead_in = max(c[1] / (rate(al, m) * .7 / len(al) + (rate(al, m) * .3 if len(al) == 1 else 0)) for c in al)
                go = dead_in <= 4
            if fighting and not go and overlap and t - since >= age and t % 1 == 0 and rnd.random() < luck and min(pools[1:]) >= .6 * HPM and pools[0] >= .7 * HPM:
                pulls = []
                for u in left:
                    if u[0] != 7 and u[0] not in pulls: pulls.append(u[0])
                for n in pulls[:ahead]:
                    cand = min((u for u in left if u[0] == n), key=lambda u: math.dist(pos, CEN[u]))
                    if math.dist(pos, CEN[cand]) > 80: continue
                    group = {cand}; g = True
                    while g:
                        g = False
                        for u in left:
                            if u not in group and any(linked(u, v) for v in group): group.add(u); g = True
                    cr = [list(c[:2]) + [0] for c in fighting] + [[c[0], HP[c[0]], m['draw']] for u in group for c in IDS[u]]
                    if spirit_left() is not None and not any(u == (7, 0) for u in group): cr.append([H, HP[H], spirit_left()])
                    if project(cr, m, pools, 0) is None: go = True; head = cand; d = math.dist(pos, CEN[cand]); break
            if go:
                take = sorted(choose(left, head, m, fighting, pools, rule, spirit_left()))
                for u in take: left.remove(u)
                if first is None: first = t + d / YD_S
                coming = (t + max(0, d - 35) / YD_S + tank_draw + (0 if rule != 'old' and leftover else 4), take, d)
                log.append((round(t), '+'.join(str(u[0]) for u in take), sum(len(IDS[u]) for u in take), len(fighting)))
        if fighting:
            hit(fighting, rate(fighting, m) * .5)
            rt = sum(RT[c[0]] for c in fighting) * m['rt'] * .35; ro = sum(RO[c[0]] for c in fighting) * m['ro'] / 4 * .54; tot = rt + 4 * ro
            if tot: pools = [min(HPM, p + (m['cap'] - tot) * n / tot * .5) for p, n in zip(pools, [rt] + [ro] * 4)]
            low += .5 if len(fighting) <= 2 else 0
        else: idle += .5; pools = [min(HPM, p + .03 * HPM) for p in pools]
        fighting = [c for c in fighting if c[1] > 0]; t += .5
        if t > 3000: break
    if trace: print('   ', log)
    return t, idle, low, min(pools)


if __name__ == '__main__':
    n = int(sys.argv[sys.argv.index('--samples') + 1]) if '--samples' in sys.argv else 200; rnd = random.Random(1903)
    dec = dict(d1=[722, 731, 792, 818, 830, 844, 860, 875, 911], a=[.54, .57, .60, .60, .61, .62, .64, .65, .68], rt=[.28, .28, .29, .30, .33, .35, .37, .39, .43],
               ro=[.98, 1.0, 1.02, 1.06, 1.14, 1.19, 1.24, 1.32, 1.39], cap=[189, 201, 210, 227, 241, 251, 260, 274, 289], draw=[9, 9.7, 10.4, 11, 11.9, 12.5, 13, 13, 14.4])
    def draw():
        m = {k: rnd.choice(v) for k, v in dec.items()}; m['d1'] *= 1e3; m['cap'] *= 1e3; return m
    M = [draw() for _ in range(n)]; med = {k: v[4] * (1e3 if k in ('d1', 'cap') else 1) for k, v in dec.items()}
    V = [('one after another, old size', 'old', 0, 0, 1, 5, 1), ('merged: new size, 4 s leftover', 'new', 0, 1, 1, 5, 1), ('this branch: overlap, first of two', 'new', 1, 1, 2, 5, 1),
         ('  only the next route pull', 'new', 1, 1, 1, 5, 1), ('  asked after 15 s', 'new', 1, 1, 2, 15, 1), ('  asked after 30 s', 'new', 1, 1, 2, 30, 1), ('  one ask in ten succeeds', 'new', 1, 1, 2, 5, .1)]
    for name, rule, ov, lo, ah, age, luck in V:
        R = [play(m, rule, ov, lo, ahead=ah, age=age, luck=luck) for m in M]; q = lambda i, p: sorted(r[i] for r in R)[int(p * (n - 1))]
        print(f"{name:38s} route pull 12 dead at s: median {q(0, .5):.0f} (10th {q(0, .1):.0f}, 90th {q(0, .9):.0f}); nobody fights {q(1, .5):.0f}, one or two creatures {q(2, .5):.0f}; lowest member health {100 * q(3, .5) / HPM:.0f}% at the end")
        if '--trace' in sys.argv: play(med, rule, ov, lo, True, ahead=ah, age=age, luck=luck)

"""The seconds from The Hoardmonger's death to the pulls of Sentinel of Winter and of Nalorakk, simulated over the party's learned values as i1903ex's
overlap_sim.py does for the first stretch: gather size, the 4 s leftover and the overlap as the code decides them, with and without this branch's rules.

usage: python3 second_sim.py [--samples N] [--trace] [--exp A]

project() is i1903ex's copy of ProjectFight. A creature's health is the damage it took in the +24 reference (health.txt), its hits are the
`bot_gather_incoming` rows. A pull is cut into packs (10 yd or one formation); a gather takes the packs its chain holds, the first of them always. The wind: 50 s
cycle, the way to a pack and back must fit into what is left of the calm (BotShelterPlan::Leave), else the party waits it out. The fight itself goes on in
the wind. Assumed: straight walks at 8.1 yd/s, no death, no cooldown or Bloodlust, every accepted overlap is carried out."""
import math, os, random, re, statistics as st, sys
HERE = os.path.dirname(os.path.abspath(__file__))
HPM = 1.4657e6; MARGIN = 1.5; YD_S = 8.1; WIND = 50; CALM = 36
Y, M_, G, T, S = 241809, 241808, 241813, 241814, 241816
AV, MA, FF, RE, TR, SQ = 241869, 241872, 241874, 241876, 241911, 250478
MY, TO, BE, SA, WA = 245139, 245143, 245145, 245190, 245146
HP = {Y: 6.52, M_: 31.24, G: 27.17, T: 24.45, S: 24.45, AV: 54.33, MA: 29.88, FF: 23.36, RE: 25.81, TR: 24.45, SQ: 27.16, MY: 24.45, TO: 27.17, BE: 25.81, SA: 21.73, WA: 46.18}
HP = {k: v * 1e6 for k, v in HP.items()}
RT = {Y: 38, M_: 166, G: 88, T: 50, S: 78, AV: 199, MA: 95, FF: 72, RE: 99, TR: 101, SQ: 104, MY: 28, TO: 172, BE: 117, SA: 85, WA: 253}
RO = {Y: 0, M_: 0, G: 18, T: 1.2, S: 104, AV: 75, MA: 0, FF: 1.4, RE: 61, TR: 154, SQ: 341, MY: 0, TO: 0, BE: 0, SA: 40, WA: 180}
SPK = {G: 517, T: 618, S: 996}
RT, RO = ({k: v * 1e3 for k, v in d.items()} for d in (RT, RO)); SPK = {e: SPK.get(e, 10 * RO[e] / 1e3) * 1e3 for e in HP}
LOGGED = {TR: 530e3, WA: 1012e3, SQ: 808e3, RE: 635e3, AV: 745e3, MY: 242e3, FF: 65e3}   # spikes.txt
FORCE = {Y: 0, M_: 8, G: 5, T: 7, S: 7, AV: 28, MA: 9, FF: 5, RE: 7, TR: 7, SQ: 50, MY: 7, TO: 5, BE: 6, SA: 5, WA: 25}
SP = {int(p[0]): (int(p[1]), float(p[3]), float(p[4]), p[7]) for p in (l.rstrip('\n').split('\t') for l in open(f'{HERE}/spawns.tsv')) if p[0].isdigit()}
ROUTE, CHAINS = {}, {}
for l in open(f'{HERE}/../i1903ea/guides/den-of-nalorakk.guide'):
    if m := re.match(r'route keystone (\d+) spawn (\S+)', l): ROUTE[int(m[1])] = [int(x) for x in m[2].split(',')]
    if m := re.match(r'pull (\d+) spawn (\S+)', l): CHAINS.update({int(x): int(m[1]) for x in m[2].split(',')})


def packs(ids):
    left = list(ids); out = []
    while left:
        s = [left.pop(0)]
        for a in s:
            for b in list(left):
                if math.dist(SP[a][1:3], SP[b][1:3]) <= 10 or (SP[a][3] != 'NULL' and SP[a][3] == SP[b][3]): left.remove(b); s.append(b)
        out.append(s)
    return out


def rate(n, m): return m['d1'] * max(1, n) ** m['a']


def hit(al, dmg):
    low = min(al, key=lambda c: c[1])
    for c in al: c[1] -= dmg * .7 / len(al)
    low[1] -= dmg * .3


def project(cr, m, pools, draw):
    cr = [list(x) for x in cr]; pool = list(pools); t = 0.0
    while t < 450:
        if not any(h > 0 for _, h, _ in cr): return True
        al = [c for c in cr if c[1] > 0 and c[2] <= t]
        if al:
            rt = sum(RT[c[0]] for c in al) * m['rt']; ro = sum(RO[c[0]] for c in al) * m['ro'] / 4
            need = [rt * .35] + [ro * .54] * 4; tot = sum(need)
            for i in range(5): pool[i] = min(HPM, pool[i] + (m['cap'] - tot) * need[i] / tot * .5) if tot else pool[i]
            if pool[0] <= 2.4 * rt: return False
            e = max((c[0] for c in al), key=lambda e: SPK[e]); own = sum(RO[c[0]] for c in al if c[0] == e) * m['ro'] / 4
            if min(pool[1:]) <= SPK[e] + 5 * (ro - own): return False
            if t >= draw: hit(al, rate(len(al), m) / MARGIN * .5)
        t += .5
    return False


OLD = dict(SPK)
# Deciles of the party's learned values (i1903ex): damage on one creature k/s, exponent, reach of the tank's and the others' rates, healing k/s, draw s.
DEC = dict(d1=[722, 731, 792, 818, 830, 844, 860, 875, 911], a=[.54, .57, .60, .60, .61, .62, .64, .65, .68], rt=[.28, .28, .29, .30, .33, .35, .37, .39, .43],
           ro=[.98, 1.0, 1.02, 1.06, 1.14, 1.19, 1.24, 1.32, 1.39], cap=[189, 201, 210, 227, 241, 251, 260, 274, 289], draw=[9, 9.7, 10.4, 11, 11.9, 12.5, 13, 13, 14.4])


def play(m, pulls, start, spikes, whole, windlap, wind, trace=False, overlap=True):
    """whole: a chain holds its route pulls whole; windlap: the overlap is asked in the calm of the wind; wind: route pull the wind starts at."""
    SPK.update(LOGGED if spikes else OLD); left = []
    for n in pulls:
        for ids in packs(ROUTE[n]): left.append(dict(n=n, ids=ids, x=st.mean(SP[i][1] for i in ids), y=st.mean(SP[i][2] for i in ids), chain=CHAINS.get(ids[0], -ids[0])))
    if whole:
        if whole == 2: [u.update(chain=61) for u in left if u['n'] in (18, 19, 20)]
        for n in pulls:
            c = [u['chain'] for u in left if u['n'] == n and u['chain'] > 0]
            for u in left:
                if u['n'] == n and c: u['chain'] = c[0]
    t = 0.0; pos = start; fight = []; coming = None; since = 0.0; pools = [HPM] * 5; idle = low = held = 0.0; log = []; began = None
    dist = lambda u: math.dist(pos, (u['x'], u['y'])); new = lambda us: [[SP[i][0], HP[SP[i][0]], 0] for u in us for i in u['ids']]
    while left or fight or coming:
        if coming and t >= coming[0]: fight += new(coming[1]); pos = (coming[1][-1]['x'], coming[1][-1]['y']); coming = None; since = t
        blows = wind is not None and began is not None
        if left and not coming:
            n0 = left[0]['n']; go = not fight; head = min((u for u in left if u['n'] == n0), key=dist)
            windy = blows and head['n'] >= wind
            if fight:
                dead = max(c[1] / (rate(len(fight), m) * (.7 / len(fight) + (.3 if len(fight) == 1 else 0))) for c in fight); go = dead <= 4
                if not go and overlap and t - since >= 5 and t % 1 == 0 and min(pools[1:]) >= .6 * HPM and pools[0] >= .7 * HPM and (windlap or not windy):
                    for n in list(dict.fromkeys(u['n'] for u in left))[:2]:
                        u = min((u for u in left if u['n'] == n), key=dist)
                        if dist(u) <= 80 and project([[c[0], c[1], 0] for c in fight] + [[c[0], c[1], m['draw']] for c in new([u])], m, pools, 0): go = True; head = u; break
            if go and windy:
                phase = (t - began) % WIND; leave = WIND - 14 - phase
                if phase >= WIND - 14 or (2 * dist(head) / YD_S + 3 > leave and leave < CALM - 3): go = False
                if not go and not fight: held += .5
            if go:
                mates = [u for u in left if u['chain'] == head['chain'] and u is not head]; take = [head]
                order = sorted(mates, key=lambda u: (u['n'], dist(u)))
                for k in range(len(order)):
                    if not project([[c[0], c[1], 0] for c in fight] + [[c[0], c[1], m['draw'] if fight else 0] for c in new(take + [order[k]])], m, pools if fight else [HPM] * 5, 0 if fight else m['draw'] * MARGIN): break
                    take.append(order[k])
                walk = max(0, dist(head) - 35) / YD_S + sum(math.dist((a['x'], a['y']), (b['x'], b['y'])) for a, b in zip(take, take[1:])) / YD_S * .5
                if wind is not None and began is None and head['n'] >= wind: began = t + walk
                for u in take: left.remove(u)
                coming = (t + walk + 7, take); log.append(f"{t:.0f}: " + '+'.join(f"{u['n']}({len(u['ids'])})" for u in take) + (f" beside {len(fight)}" if fight else ''))
        if fight:
            hit(fight, rate(len(fight), m) * .5); low += .5 if len(fight) <= 2 else 0
            rt = sum(RT[c[0]] for c in fight) * m['rt'] * .35; ro = sum(RO[c[0]] for c in fight) * m['ro'] / 4 * .54; tot = rt + 4 * ro
            if tot: pools = [min(HPM, p + (m['cap'] - tot) * n / tot * .5) for p, n in zip(pools, [rt] + [ro] * 4)]
        else: idle += .5; pools = [min(HPM, p + .03 * HPM) for p in pools]
        fight = [c for c in fight if c[1] > 0]; t += .5
        if t > 3000: break
    if trace: print('    ' + '; '.join(log))
    return t, idle, low, held, min(pools)


if __name__ == '__main__':
    a = sys.argv; n = int(a[a.index('--samples') + 1]) if '--samples' in a else 200; rnd = random.Random(1903)
    def draw():
        m = {k: rnd.choice(v) for k, v in DEC.items()}; m['d1'] *= 1e3; m['cap'] *= 1e3
        if '--exp' in a: m['a'] = float(a[a.index('--exp') + 1])
        return m
    MS = [draw() for _ in range(n)]; med = {k: v[4] * (1e3 if k in ('d1', 'cap') else 1) for k, v in DEC.items()}
    W = list(range(16, 23)); H = [23, 24, 25, 26, 27]
    A0, A1 = (4242, -5284), (4528, -4906); X = W[:-1]
    V = [('valley and Enduring Winter: merged tree', W, A0, 0, 0, 0, 19), ('  measured spikes alone', W, A0, 1, 0, 0, 19), ('  whole chains alone', W, A0, 0, 1, 0, 19), ('  overlap in the calm alone', W, A0, 0, 0, 1, 19),
         ('  route pull 22 left out alone', X, A0, 0, 0, 0, 19), ('  measured spikes + whole chains', W, A0, 1, 1, 0, 19), ('  + overlap in the calm', W, A0, 1, 1, 1, 19), ('  + route pull 22 left out: all four', X, A0, 1, 1, 1, 19),
         ('  all four, route pulls 18 to 20 in one chain', X, A0, 1, 2, 1, 19),
         ('Heart of Rage to Nanea: merged tree', H, A1, 0, 0, 0, None), ('  measured spikes', H, A1, 1, 0, 0, None)]
    for name, p, s0, sk, whole, wl, wind in V:
        R = [play(m, p, s0, sk, whole, wl, wind) for m in MS]; q = lambda i, x: sorted(r[i] for r in R)[int(x * (n - 1))]
        print(f"{name:42s} last creature dead after {q(0, .5):.0f} s ({q(0, .1):.0f}-{q(0, .9):.0f}); nobody fights {q(1, .5):.0f}, one or two alive {q(2, .5):.0f}, held for the wind {q(3, .5):.0f}; lowest pool {100 * q(4, .5) / HPM:.0f}%")
        if '--trace' in a: play(med, p, s0, sk, whole, wl, wind, True)

"""cause.py PKL.. [-v] - every melee swing landed on a member other than the tank before The Hoardmonger's pull: why its creature was on that member.
Threat is rebuilt from the damage rows (a tank's x THREAT of its role aura, a taunt = the top's), so it is an estimate. Causes, first that holds:
 tank dead (died up to 180 s before and has struck nothing from 8 s after it on: ground effects and pets outlive it) | no tank hit: the tank had not struck the creature | first hit: under 4 s after the tank's first strike of it | taunt end: a taunt of the tank on it within 8 s before | tank away: tank over 8 yd from the member (the creature stands on it), 3 s without a tank strike | passed: the member's threat over the tank's | other"""
import collections as C, pickle, sys, math
from first import *
TAUNT = {115546, 56222, 49576}; MULT = 9.0
def cases(r):
    ev = r['ev']; t0, t1 = window(r); cls = r['cls']; tank = next((n for n, k in cls.items() if k in TANKS), '')
    T = C.defaultdict(lambda: C.defaultdict(list)); pos = C.defaultdict(list)
    for x in ev.get('done', []): T[x[2]][x[1]].append((x[0], x[5], x[4], x[10])); pos[x[1]].append((x[0], x[8], x[9]))
    for x in ev.get('taken', []): pos[x[1]].append((x[0], x[12], x[13]))
    for p in pos.values(): p.sort()
    dead = [x[0] for x in ev.get('died', []) if x[1] == tank]; died = sorted((x[0], x[1]) for x in ev.get('died', []))
    taunts = [(x[0], x[3], x[2]) for x in ev.get('cast', []) if x[1] == tank and x[2] in TAUNT]
    eng = {d['guid']: s for s, n, d in ev.get('engaged', [])}; last = {}; on = C.defaultdict(list)
    for x in ev.get('taken', []):
        if x[5] == 'melee' and not x[4]: on[x[2]].append((x[0], x[1]))
    S = [x for x in ev.get('done', []) if x[1] == tank]
    def at(n, t):
        q = [p for p in pos[n] if abs(p[0] - t) < 1.5 and p[1] is not None]; return min(q, key=lambda p: abs(p[0] - t))[1:] if q else None
    for x in ev.get('taken', []):
        if x[4] or x[5] != 'melee' or not t0 <= x[0] <= t1 or not x[2].startswith('Creature') or cls.get(x[1], 0) in TANKS or x[6] in MISSED: continue
        t, m, g, e = x[:4]; h = T[g]; mine = [q for q in h[tank] if q[0] < t]; f = {n: sum(q[1] for q in v if q[0] < t) for n, v in h.items() if n != tank}
        th = sum(q[1] for q in mine) * MULT; my = f.get(m, 0); a, b = at(tank, t), at(m, t); yd = math.dist(a, b) if a and b else -1
        first = min((q[0] for v in h.values() for q in v), default=t); since = t - mine[0][0] if mine else -1; lastk = t - mine[-1][0] if mine else 99
        ta = [t - q for q, _, s in taunts if 0 <= t - q < 12]; prev = [q for q in on[g] if q[0] < t - .01]; prevon = prev[-1][1] if prev else ''
        if any(0 < t - q < 180 and not any(q + 8 < k[0] < t for k in S) for q in dead): c = 'tank dead'
        elif not mine: c = 'no tank hit'
        elif since < 4: c = 'under 4 s after the tank\'s first hit'
        elif my > th: c = 'threat passed'
        elif lastk > 3 or yd > 10: c = 'tank away'
        else: c = 'other'
        fd = next((d for d in died if d[1] == m and 0 <= d[0] - t < 4 and not any(0 < d[0] - o[0] < 60 for o in died)), None)
        yield dict(p=r['tag'] + r['party'], t=round(t, 1), m=SPEC.get(cls.get(m), '?'), e=e, g=g[-6:], c=c, hit=x[7], hp=round(x[7] / x[10], 2) if x[10] else 0, th=round(th / 1e6, 2), my=round(my / 1e6, 2), n=len(mine), since=round(since, 1), last=round(lastk, 1), yd=round(yd, 1), fight=round(t - first, 1), taunt=round(min(ta), 1) if ta else '-', prev=SPEC.get(cls.get(prevon), '-'), fd=bool(fd))
if __name__ == '__main__':
    v = '-v' in sys.argv; ALL = []
    for f in [a for a in sys.argv[1:] if a != '-v']:
        for tag, R in waves(f):
            S = [c for r in R for c in cases(r)]; sec = sum(window(r)[1] - window(r)[0] for r in R); K = C.Counter(c['c'] for c in S)
            ALL += S if tag != 'ks' else []
            print(tag, len(S), f'swings, {len(S)/sec*60:.2f} a minute'); 
            for k, n in K.most_common():
                q = [c for c in S if c['c'] == k]; print(f'  {k:38} {n:3} {sum(c["hit"] for c in q)/1e6:6.1f}M before a first death {sum(c["fd"] for c in q):2} | {C.Counter(c["e"] for c in q).most_common(5)} | {C.Counter(c["m"] for c in q).most_common()}')
            if v:
                for c in S:
                    if c['hit'] > 1e5: print('   ', *(f'{k}={x}' for k, x in c.items() if k != 'c'), '|', c['c'])
    print('the earlier group together', len(ALL), [(k, n, f'{100*n/len(ALL):.0f}%') for k, n in C.Counter(c['c'] for c in ALL).most_common()], 'before a first death', C.Counter(c['c'] for c in ALL if c['fd']).most_common())

"""bins.py: the damage gain by creatures alive, from paired replays of the recorded gathers -> gain.json. party: our recorded parties' damage a second at that count (where.txt)"""
import sys, os, json, collections; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import dev, dsim, where
from concurrent.futures import ProcessPoolExecutor
B = ((1, 1), (2, 4), (5, 9), (10, 99))
def one(a):
    f, i, seed = a; g = dev.G[i]; R = dev.ROWS.get(f) or dev.ROWS.setdefault(f, dsim.Rows(f)); end = min(g['first'] or g['n'], g['n'], 90); s = dsim.Sim(g, R, factor=1., seed=seed * 1000 + i); A = collections.Counter(); T = collections.Counter(); h = s.hit
    def hit(sp, a, n=1, crit=None):
        b = sum(s.dmg.values()); h(sp, a, n, crit); A[s.enem()] += sum(s.dmg.values()) - b
    s.hit = hit; dsim._run(s, end); e = min(end, s.dead.get(s.h, 1e9))
    for t in range(int(e)): T[g['alive'][t] if t < len(g['alive']) else 0] += 1
    return f, A, T
if __name__ == '__main__':
    F = sys.argv[1:3]; S = {f: (collections.Counter(), collections.Counter()) for f in F}
    J = [(f, i, s) for f in F for i, g in enumerate(dev.G) if min(g['first'] or g['n'], g['n']) >= 15 for s in range(4)]
    with ProcessPoolExecutor(20) as ex:
        for f, A, T in ex.map(one, J, chunksize=20): S[f][0].update(A); S[f][1].update(T)
    pd = collections.Counter(); ps = collections.Counter(); rec = collections.Counter()
    for r in where.R:
        if r['side'] != 'ours': continue
        al = where.alive(r); hd = where.hdead(r)
        for s in range(int(min(r['end'], hd))): ps[where.place(r, al, s)] += 1
        for v in r['pdmg'].values():
            for t, a, g, e in v:
                if t < hd: pd[where.place(r, al, t)] += a
        for t, sp, a, g, e, p, c in r['dmg']:
            if t < hd and sp in (285452, 188443, 188196, 188389): rec[where.place(r, al, t)] += a
    out = {}
    for a, b in B:
        q = lambda f: sum(v for k, v in S[f][0].items() if a <= k <= b) / max(1, sum(v for k, v in S[f][1].items() if a <= k <= b)) / 1e3
        p = f'trash {a}-{b}'; out[p] = dict(before=q(F[0]), after=q(F[1]), recorded=rec[p] / ps[p] / 1e3, party=pd[p] / ps[p] / 1e3, seconds=ps[p]); o = out[p]
        print(f"{p:12s} healer's casts, k/s: recorded builds {o['recorded']:.0f} | replay before {o['before']:.0f} after {o['after']:.0f} | party {o['party']:.0f} | gain {100 * (o['after'] - o['before']) / o['party']:.1f}% of the party")
    json.dump(out, open(dev.TMP + '/gain.json', 'w'), indent=1)

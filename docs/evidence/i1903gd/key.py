"""key.py [--samples N]: seconds of a whole key with the healer's damage gain, by i1903fq's levels.py: the same draws, the party's damage a second raised by the gain at
the number of creatures alive (gain.json of bins.py) and at the bosses. The projection that allows pulls is left alone.
usage: key.py BOSS_GAIN_K   the healer's gain at a boss, k/s, over BOSS_PARTY = 810 k/s (docs/evidence/i1903ek: our five specs on The Hoardmonger alone)"""
import sys, os, json, statistics as st
sys.dont_write_bytecode = True; D = os.path.dirname(os.path.abspath(__file__)); EV = os.environ.get('GD_EV', os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, EV + '/i1903fq'); BG = float(sys.argv[1]) if len(sys.argv) > 1 else 12.; N = int(sys.argv[2]) if len(sys.argv) > 2 else 400; sys.argv = sys.argv[:1]
import levels, multiprocessing as mp
g = json.load(open(os.environ.get('GD_TMP', '/tmp/gd') + '/gain.json')); W = json.load(open(EV + '/i1903fq/walks.json'))
def gain(n, k): k = k * 1.; b = '1-1' if n <= 1 else '2-4' if n < 5 else '5-9' if n < 10 else '10-99'; x = g[f'trash {b}']; return 1 + k * (x['after'] - x['before']) / x['party']
RX, RS, T0 = levels.X.rate, levels.S.rate, dict(levels.T)
def job(a):
    l, i, k = a; levels.X.rate = lambda al, m: RX(al, m) * gain(len(al), k); levels.S.rate = lambda n, m: RS(n, m) * gain(n, k); f = 1 + k * BG / 810
    for b in ('The Hoardmonger', 'Sentinel of Winter', 'Nalorakk'): levels.T[b] = tuple(x / f for x in T0[b][:3]) + (1,)
    r = levels.party(l, i, bosses=True, walks=W); r['Nanea'] /= gain(1, k); return r
if __name__ == '__main__':
    print(f'healer gain at a boss {BG:.0f}k/s; k = share of the replayed gain that a server run keeps')
    with mp.Pool() as p:
        for l in (20, 24):
            R = {k: p.map(job, [(l, i, k) for i in range(N)], chunksize=4) for k in (0, .5, 1)}; T = {k: [sum(r.values()) for r in v] for k, v in R.items()}
            for k in (.5, 1):
                d = [a - b for a, b in zip(T[0], T[k])]; bo = [sum(a[b] - c[b] for b in ('The Hoardmonger', 'Sentinel of Winter', 'Nalorakk')) for a, c in zip(R[0], R[k])]
                print(f'+{l} k={k}: median key {st.median(T[0]):.0f} > {st.median(T[k]):.0f} s; a draw saves mean {st.mean(d):.1f} s (bosses {st.mean(bo):.1f}, the rest {st.mean(d) - st.mean(bo):.1f}), standard error {st.stdev(d) / N ** .5:.1f}; in time {100 * sum(x <= 1921 for x in T[0]) / N:.0f}% > {100 * sum(x <= 1921 for x in T[k]) / N:.0f}%')

"""curve.py: the party's damage a second by the creatures fighting, from 5 s after the last arrival of the gather's first 80 percent; the least-squares M and a of M n^a over ln n (d1 in M/s)."""
import collections as C, math, statistics as st
from tank_stats import F
def seconds(f):
    L = list(f['life'].values()); arr = sorted(l[0] for l in L); stand = max(0, arr[int(.8 * (len(arr) - 1))]) + 5
    end = min([d[0] for d in f['deaths']] + [len(f['dmg'])])
    for i in range(int(stand), int(end)):
        n = sum(l[0] <= i <= l[1] for l in L)
        if n: yield n, f['dmg'][i], i - stand
if __name__ == '__main__':
    G = C.defaultdict(lambda: C.defaultdict(list))
    for f in F:
        if f['boss'] or len(f['life']) < 4: continue
        for n, d, s in seconds(f): G[f['spec'], 'log' if f['src'] == 'ref' else f['src'], f['level']][n].append(d)
    print('group | n: M/s (seconds) ... | fit d1*M, a')
    for k, v in sorted(G.items()):
        sw = sx = sy = sxx = sxy = 0
        for n, d in v.items():
            m = st.mean(d); w = len(d)
            if w < 5 or m <= 0: continue
            x, z = math.log(n), math.log(m); sw += w; sx += w * x; sy += w * z; sxx += w * x * x; sxy += w * x * z
        a = (sw * sxy - sx * sy) / (sw * sxx - sx * sx)
        b = C.defaultdict(list)
        for n, d in v.items(): b[1 if n < 2 else 3 if n < 5 else 6 if n < 8 else 9 if n < 12 else 13 if n < 16 else 17 if n < 21 else 23] += d
        print(*k, '|', ' '.join(f'~{n}:{st.mean(d) / 1e6:.2f}({len(d)})' for n, d in sorted(b.items())), f'| {math.exp((sy - a * sx) / sw) / 1e6:.2f} {a:.2f}')

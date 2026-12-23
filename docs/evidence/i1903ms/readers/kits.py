"""kits.py: the tank's and the healer's rows measured on gathers no boss is beside, up to the first death: raw, health lost and own healing over what the entry rows give for the creatures alive,
the deviation over 5 s of the loss less the healing over the root of the sum of the creatures' squared mean losses, the healing the members gave one another, the party's curve."""
import collections as C, math, statistics as st, sys
import replay as R
clean = R.clean
def measure(v):
    g = C.Counter(); peaks = []; curve = C.defaultdict(list)
    for f in v:
        k = R.mult(f['level']) / R.mult(24); end = min([d[0] for d in f['deaths']] + [len(f['t_raw'])]); n = int(end); g['sec'] += n; g['n'] += 1
        own_o = own_t = 0.0; U = [l for l in f['life'].values() if l[2] in R.SEED]
        for l in U: s = max(0, min(end, l[1]) - max(0, l[0])); g['rt'] += s * R.SEED[l[2]][0] * k; own_o = own_o + s * R.SEED[l[2]][1] * k; own_t = own_t + s * R.SEED[l[2]][0] * k
        rowed = own_o > .2 * own_t; g['ro'] += own_o * rowed; g['ol'] += sum(f['o_lost'][:n]) * rowed   # a gather whose rows hold next to nothing for the others tells nothing of their share
        for x in ('t_raw', 't_lost', 't_own_heal', 'o_lost', 'o_own', 'dmg', 't_own_eff'): g[x] += sum(f[x][:n])
        if n >= 20: peaks.append(R.heal(f))
        arr = sorted(l[0] for l in U); stand = max(0, arr[int(.8 * (len(arr) - 1))]) + 5 if arr else 0
        for i in range(int(stand), n):
            c = sum(l[0] <= i <= l[1] for l in U)
            if c: curve[c].append(f['dmg'][i])
        for m, (L, H, mx) in f['by'].items():
            r = m[0] if m[0] == 't' else 'o'
            for a in range(0, n - 24, 25):
                w = [(sum(L[a + i:a + i + 5]) / 5, sum(H[a + i:a + i + 5]) / 5) for i in range(0, 25, 5)]; ml = st.mean(x for x, _ in w)
                if r == 'o' and not rowed: continue
                sq = sum((R.SEED[l[2]][r == 'o'] * k) ** 2 for l in U for i in range(0, 25, 5) if l[0] <= a + i + 2 <= l[1]) / 5; g[r + 'l2'] += sq; g[r + 'l1'] += ml; g[r + 'w'] += 1; g[r + 'nv'] += st.variance([x - y for x, y in w])
    sw = sx = sy = sxx = sxy = 0
    for c, d in curve.items():
        m = st.mean(d); w = len(d)
        if w >= 5 and m > 0: x, z = math.log(c), math.log(m); sw += w; sx += w * x; sy += w * z; sxx += w * x * x; sxy += w * x * z
    det = sw * sxx - sx * sx; a = (sw * sxy - sx * sy) / det if det > 0 else 0; d1 = math.exp((sy - a * sx) / sw) if sw else 0
    return dict(n=g['n'], sec=g['sec'], raw=g['t_raw'] / g['rt'], reach=g['t_lost'] / g['rt'], own=g['t_own_heal'] / g['rt'], own_dmg=g['t_own_heal'] / max(1, g['dmg']), spread=math.sqrt(g['tnv'] / max(1, g['tl2'])) / (g['t_lost'] / g['rt']), other=g['ol'] / max(1, g['ro']), ospread=math.sqrt(g['onv'] / max(1, g['ol2'])) / max(1e-9, g['ol'] / max(1, g['ro']) / 4), heal=st.median(peaks) if peaks else 0, healmax=max(peaks, default=0), d1=d1, a=a)
def group(f): return (f['spec'], 'log' if f['src'] == 'ref' else 'kt' if f['src'] == 'kt' else 'mj' if f['src'] == 'mj' else 'before' if f['spec'] == 'Blood' else 'ours', f['level'])
if __name__ == '__main__':
    G = C.defaultdict(list)
    for f in R.F:
        if clean(f) and len(f['life']) >= 4: G[group(f)].append(f)
    for k, v in sorted(G.items()): print(*k, ' '.join(f'{a}={b:.0f}' if b > 100 else f'{a}={b:.2f}' for a, b in measure(v).items()))
    for f in R.F:
        if f['src'] == 'ref' and clean(f): m = measure([f]); print(f['spec'], round(f['at']), ' '.join(f'{a}={m[a]:.2f}' for a in ('raw', 'reach', 'own', 'spread', 'other', 'ospread')), f"heal={m['heal']/1e3:.0f}k")

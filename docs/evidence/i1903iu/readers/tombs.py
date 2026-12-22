"""tombs.py SET...: by keystone level, each Glacial Tomb volley with three or more held: seconds until every tomb is broken (broken on time: within 7 s, before
a Pulverize that begins 4 s after it lands), the tombs still standing when Pulverize lands, the damage a second on tombs over the first 4 and the next 4 seconds."""
import statistics as S
from afights import *
for s in sys.argv[1:]:
    R = collections.defaultdict(list)
    for f in fights(s):
        nx = [v['land'] for v in f['vol']][1:] + [1e9]; P = [t for t, sp, *_ in f['ecasts'] if sp == PULV]
        for v, z in zip(f['vol'], nx):
            if len(v['held']) < 3: continue
            T = tomb_strikes(f, v, z); p = next((t for t in P if 0 < t - v['land'] < 8), None)
            a = sum(r[4] for r in f['done'] if r[3] == TOMBN and v['land'] <= r[0] < v['land'] + 4) / 4e6; b = sum(r[4] for r in f['done'] if r[3] == TOMBN and v['land'] + 4 <= r[0] < min(z, v['land'] + 8)) / 4e6
            fr = max(v['held'].values()) + 1; still = sum(1 for m in v['held'] if p and any(x[3] == TOMB and x[1] == m and x[0] > p + 2 for x in f['taken'] if x[0] < p + 5)) if p else None
            R[f['lv']].append((fr, a, b, still, {m: x + 1 for m, x in v['held'].items()}))
    for lv, V in sorted(R.items()):
        w = sorted(x[0] for x in V); st = [x[3] for x in V if x[3] is not None]
        print(f"{s} +{lv}: volleys {len(V)}, all free s median {S.median(w):.0f} p90 {w[int(.9 * len(w))]:.0f} max {w[-1]:.0f}; healer {S.median(x[4].get('Resto', 0) for x in V):.0f}; M/s on tombs 0-4 s {S.median(x[1] for x in V):.2f}, 4-8 s {S.median(x[2] for x in V):.2f}; followed by Pulverize {len(st)}, members still held after its second second {sum(st)} in {sum(x > 0 for x in st)} volleys")

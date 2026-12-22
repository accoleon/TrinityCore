"""Our simulated key at +24, by part: seconds by creatures alive, nobody fighting, damage; the pulls of one median draw. usage: python3 ours.py [--old] [--out]

--old: the simulations' own strike rule; --out: without the three packs the changed guide leaves standing."""
import collections, statistics as st, simlib as Z
BINS = [(1, 1), (2, 2), (3, 4), (5, 7), (8, 99)]
import sys; Z.strikes('--old' not in sys.argv); Z.packs_out('--out' in sys.argv)
R, C = Z.central(); keys = [sum(r.values()) for r, _, _ in R]; n = len(C)
print(f"median {Z.L.q(keys, .5):.0f} s, the {n} draws round it: mean {st.mean(sum(r.values()) for r, _, _ in C):.0f} s")
print('| part | s | walk or draw | waiting | one alive, s / M a s | 2 | 3-4 | 5-7 | 8+ | damage M |\n|' + '---|' * 10)
tot = 0
for p in Z.L.ORDER:
    s = st.mean(r[p] for r, _, _ in C); tot += s; rec = [x for _, q, _ in C for x in q if x[0] == p]
    if not rec: print(f'| {p} | {s:.0f} |' + ' |' * 8); continue
    w = sum(x[1] for x in rec if x[4] == 'way') / n; h = sum(x[1] for x in rec if x[4] == 'wait') / n; c = []
    for lo, hi in BINS:
        a = [x for x in rec if lo <= x[2] <= hi]; t = sum(x[1] for x in a); c.append(f'{t / n:.0f} / {sum(x[3] for x in a) / max(t, .1) / 1e6:.2f}')
    print(f'| {p} | {s:.0f} | {w:.0f} | {h:.0f} | ' + ' | '.join(c) + f' | {sum(x[3] for x in rec) / n / 1e6:.0f} |')
print(f'total {tot:.0f}')
r, _, log = C[n // 2]
print('one draw:', {k: round(v) for k, v in r.items()})
for l in log: print(f'  {l[0]:18s} leaves {l[1]:6.1f} arrives {l[2]:6.1f} route pulls {l[3]:14s} {l[4]:2d} creatures beside {l[5]}, {l[6]:.0f}')

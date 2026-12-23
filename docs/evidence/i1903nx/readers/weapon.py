#!/usr/bin/env python3
"""weapon.py PKL: what a second Dancing Rune Weapon of the cast adds, per number of creatures struck in a 5 s window: rune weapon damage in the 12 s after each
cast 49028, the weapons then up (strikes of weapons over the own strikes they repeat), and that damage once more per weapon of the cast; the 6 % of
Dance of Midnight 1264407 on the rest of the window's damage beside it. k/s over all of the band's seconds."""
import sys, pickle, collections as C
D = pickle.load(open(sys.argv[1], 'rb')); B = ['1-2', '3-5', '6-7', '8+']; bk = lambda n: B[0] if n < 3 else B[1] if n < 6 else B[2] if n < 8 else B[3]
for g in ('log 26968381', '+24', '+20'):
    sec = C.Counter(); wd = C.Counter(); od = C.Counter(); ws = C.Counter(); os_ = C.Counter()
    for k, v in D.items():
        if not k.startswith(g): continue
        W = C.defaultdict(set); T = [t for t, s in v['cs'] if s == 49028]
        for d in v['dm']: W[int(d[0] // 5)].add(d[5])
        for s in W.values(): sec[bk(len(s))] += 5
        for d in v['dm']:
            if not any(0 <= d[0] - t <= 12 for t in T): continue
            b = bk(len(W[int(d[0] // 5)]))
            if d[3] == 27893:
                if d[1] != 55078: wd[b] += d[2]; ws[b] += d[1] == 49998
            elif not d[3]:
                od[b] += d[2]; os_[b] += d[1] == 49998
    print(g)
    for b in B:
        n = ws[b] / max(1, os_[b]); add = wd[b] / max(n, 1) / 1000 / sec[b]; six = (od[b] + wd[b]) * .06 / 1000 / sec[b]
        print(f"  {b:4s} {sec[b]:5d} s: weapon strikes in the window {wd[b] / 1000 / sec[b]:5.1f} k/s, weapons up {n:.2f}; one more weapon {add:5.1f} k/s, 6 % {six:4.1f} k/s")
    print('  over all seconds: one more weapon %.1f k/s, 6 %% %.1f k/s' % (sum(wd[b] / max(ws[b] / max(1, os_[b]), 1) for b in B) / 1000 / sum(sec.values()), sum(od[b] + wd[b] for b in B) * .06 / 1000 / sum(sec.values())))

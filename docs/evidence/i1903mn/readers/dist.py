#!/usr/bin/env python3
"""dist.py SPEC DB REGEX: per spell id whose name matches: events, events per 150 ms group, noncritical hits that did not kill at 10, 25, 50, 75, 90 percent,
critical over noncritical median; reference, other logs, ours."""
import sys, re, collections as C, statistics as S
from abil import refs, ref_side, our_side, mpc
spec, db, rx = sys.argv[1:4]; sp = mpc.Spells(); R = [[], [], []]; first = True
for rid, r, end in refs():
    v = ref_side(r, end, spec)
    if v: sp.names.update({k: n for k, n in r.master()[1].items() if n}); R[0 if first else 1] += v; first = False
R[2] = our_side(mpc.Ours(db), spec); rows = C.defaultdict(dict)
for i, sides in enumerate(R):
    secs = sum(mpc.combat_seconds([d[0] for d in dm]) for dm, cs in sides if dm)
    ev = C.defaultdict(list)
    for j, (dm, cs) in enumerate(sides):
        for t, s, a, pet, cr, tg, k in dm:
            if re.search(rx, sp.name(s)): ev[(bool(pet), s)].append((j, t, a, cr, k))
        for t, s in cs:
            if re.search(rx, sp.name(s)): ev[(bool(pet) * 0, s)].append((j, t, None, 0, 0))
    for key, v in ev.items():
        v.sort(key=lambda x: x[:2]); h = [x for x in v if x[2] is not None]; g = 0; last = (None, 0)
        for x in h:
            if x[0] != last[0] or x[1] - last[1] > .15: g += 1
            last = x[:2]
        n = sorted(x[2] for x in h if not x[3] and not x[4] and x[2]); c = [x[2] for x in h if x[3] and not x[4]]
        q = lambda p: n[min(len(n) - 1, int(p * len(n)))] if n else 0
        rows[key][i] = f"casts/min {sum(x[2] is None for x in v) / secs * 60:5.2f} groups/min {g / secs * 60:6.2f} hits/group {len(h) / max(g, 1):5.2f} noncrit n {len(n):5d}: {q(.1):7.0f} {q(.25):7.0f} {q(.5):7.0f} {q(.75):7.0f} {q(.9):7.0f}  mean {S.mean(n) if n else 0:7.0f} crit {len(c) / max(len(h), 1) * 100:4.1f}% median {S.median(c) if c else 0:7.0f}"
for (pet, s), v in sorted(rows.items(), key=lambda kv: (sp.name(kv[0][1]), kv[0])):
    print(f"{'pet ' if pet else ''}{sp.name(s)} {s}")
    for i, lab in enumerate(('ref', 'others', 'ours')):
        if i in v: print(f'   {lab:7s}{v[i]}')

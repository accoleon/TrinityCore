"""The references' keys on the parts of ours.py, one clock from the key start. usage: uv run -q --no-project --with 'click>=8.5,<9' python3 refs.py RUN_ID...

A creature fights from its first hit dealt or taken to its last (../i1903fl/after_clock.py); summons apart. A part begins at a boss's first or last hit or at the first
hit of the next part's first creature; `after the last pack` is the time from the death of the last creature of a stretch to the next boss's first hit."""
import collections, pathlib, statistics as st, sys
EV = pathlib.Path(__file__).resolve().parent.parent; sys.path.insert(0, str(EV / 'i1903fl')); import after_clock as A
BINS = [(1, 1), (2, 2), (3, 4), (5, 7), (8, 99)]
def creatures(hits):
    F = {}
    for t, e, k, a in hits:
        if e in A.SUMMONS or e not in A.VALLEY | A.WINTER | A.HEART | {A.HOARD, A.SENT, A.NANEA, A.NAL, 245855}: continue
        x = F.setdefault(k, [None, t, 0.0, e])
        if a and x[0] is None or (x[0] is None and e != 250478): x[0] = t
        x[1] = max(x[1], t); x[2] += a
    return {k: x for k, x in F.items() if x[2] >= 2e6 and x[0] is not None}
def bounds(hits, F):
    f = lambda e: min(x[0] for x in F.values() if x[3] == e); l = lambda e: max(x[1] for x in F.values() if x[3] == e); H, Se, Na, Nl = A.HOARD, A.SENT, A.NANEA, A.NAL
    early = [x for x in F.values() if x[0] < f(H) and x[3] != H and x[1] < f(H) - 1]; carried = [x for x in F.values() if x[0] < f(H) and x[1] >= f(H) and x[3] != H]
    c12 = max(x[1] for x in early); val = min(x[0] for x in F.values() if x[0] > l(H)); win = [x for x in F.values() if val <= x[0] < f(Se)]
    heart = min(x[0] for x in F.values() if x[3] in A.HEART); hl = max(x[1] for x in F.values() if x[3] in A.HEART and x[0] < f(Na)); hl = min(hl, f(Na))
    b = [('route pulls 1-12', 0, c12), ('to The Hoardmonger', c12, f(H)), ('The Hoardmonger', f(H), l(H)), ('walk to route pull 16', l(H), val), ('route pulls 16-21', val, min(f(Se), max(x[1] for x in win))),
         ('to Sentinel of Winter', min(f(Se), max(x[1] for x in win)), f(Se)), ('Sentinel of Winter', f(Se), l(Se)), ('to route pull 23', l(Se), heart), ('route pulls 23-27', heart, hl), ('to Nanea', hl, f(Na)), ('Nanea', f(Na), l(Na)), ('to Nalorakk', l(Na), f(Nl)), ('Nalorakk', f(Nl), l(Nl))]
    return b, len(carried), sum(x[2] for x in carried)
def rows(rid, m):
    name, hits = A.ref(rid, m); F = creatures(hits); b, nc, _ = bounds(hits, F); dps = collections.Counter(); out = []
    for t, e, k, a in hits:
        if k in F: dps[int(t)] += a
    for p, lo, hi in b:
        al = {s: sum(1 for x in F.values() if x[0] < s + 1 and x[1] >= s) for s in range(round(lo), round(hi))}
        c = [(len(S), sum(dps[s] for s in S) / max(1, len(S)) / 1e6) for S in ([s for s, v in al.items() if lo_ <= v <= hi_] for lo_, hi_ in BINS)]
        out.append((p, hi - lo, sum(1 for v in al.values() if not v), c, sum(dps[s] for s in al) / 1e6, [x for x in F.values() if lo <= x[0] < hi]))
    return name, out, F, dps, b
if __name__ == '__main__':
    m = A.mpc()
    for rid in sys.argv[1:]:
        name, out, F, dps, b = rows(rid, m); print(f'\n{name}: {b[-1][2]:.0f} s to Nalorakk\'s last hit\n| part | s | nobody fights | one alive, s / M a s | 2 | 3-4 | 5-7 | 8+ | damage M | creatures first hit | their damage M |\n|' + '---|' * 11)
        for p, s, idle, c, d, new in out: print(f'| {p} | {s:.0f} | {idle} | ' + ' | '.join(f'{a} / {v:.2f}' if a else '0' for a, v in c) + f' | {d:.0f} | {len(new)} | {sum(x[2] for x in new) / 1e6:.0f} |')
        print('stands: ' + '; '.join(f'{x[3]}@{x[0]:.0f}-{x[1]:.0f}' for x in sorted(F.values(), key=lambda x: x[0])))

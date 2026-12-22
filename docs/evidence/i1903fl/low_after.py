"""The stretches of LOW_S seconds and more with one or two creatures fighting after The Hoardmonger, by creature.

usage: uv run --no-project --with 'click>=8.5,<9' python3 low_after.py ours DB RUN [--party SFX] | ref RUN_ID [--gaps]"""
import collections, sys
import after_clock as A
LOW_S = 8
a = sys.argv[1:]; src = [A.ref(x, A.mpc()) for x in a[1:] if x.isdigit()] if a[0] == 'ref' else A.ours(a[1], int(a[2]), 0)
only = a[a.index('--party') + 1] if '--party' in a else None; sums = collections.Counter(); n = 0
for name, hits in src:
    if only and not name.startswith(only): continue
    b = A.cut(hits); F = {}; n += 1
    for t, e, k, d in hits:
        if e in A.SUMMONS or t < b[0] or e not in A.VALLEY | A.WINTER | A.HEART | {A.SENT, A.NANEA, A.NAL}: continue
        x = F.setdefault(k, [t, t, 0.0, e]); x[1] = t; x[2] += d
    end = int(b[-1] or max(x[1] for x in F.values())); cur = None; print('#', name)
    for s in range(int(b[0]), end + 2):
        al = frozenset(k for k, x in F.items() if x[0] < s + 1 and x[1] >= s)
        if cur and (al != cur[1] or s > end):
            if 0 < len(cur[1]) <= 2 and s - cur[0] >= LOW_S:
                who = ' + '.join(sorted(str(F[k][3]) for k in cur[1])); sums[who] += s - cur[0]
                print(f"  {cur[0]}-{s} {s - cur[0]} s {who} dealt {sum(d for t, e, k, d in hits if k in cur[1] and cur[0] <= t < s) / 1e6:.1f}M " + ' '.join(f"alive {F[k][0]:.0f}-{F[k][1]:.0f}" for k in cur[1]))
            cur = None
        if not cur: cur = (s, al)
print('mean s a party:', ', '.join(f'{k} {v / max(1, n):.0f}' for k, v in sums.most_common(12)))

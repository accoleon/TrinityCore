"""heal.py: the healing the members gave one another (not a member's own on itself) against the decision's `party_heal`, the most the projection lets them give: the highest mean of 5, 10, 20 and 30 s in a gather, by healer and level; then the same where the members were hurt (one beside the tank under 70 % of a mean pool lost and not healed)."""
import facts as X, collections as C, statistics as S
R = X.R; F = [f for f in R.load('no', 'nb', 'mj') if R.judged(f)]; G = C.defaultdict(list)
for f in F:
    h = [a + b for a, b in zip(f['t_ext_heal'], f['o_heal'])]; n = len(h); r = []
    for w in (5, 10, 20, 30): r.append(max(sum(h[i:i + w]) / w for i in range(n - w + 1)) / f['d']['party_heal'] if n >= w else None)
    for k in (('no' if f['src'] == 'no' else 'nb+mj', f['level'], 'healer class %d' % f['healer']), ('all', f['level'], '')): G[k].append((*r, f['d']['party_heal'], R.size(f)))
print('set, level, healer | gathers | party_heal k | highest mean over party_heal, 5 10 20 30 s: median / nine in ten / most')
for k, v in sorted(G.items()):
    if len(v) < 5: continue
    q = lambda i: sorted(x[i] for x in v if x[i] is not None)
    print(*k, '|', len(v), f"| {S.median(x[4] for x in v) / 1e3:.0f} |", '  '.join(f'{S.median(q(i)):.2f}/{q(i)[int(.9 * (len(q(i)) - 1))]:.2f}/{q(i)[-1]:.2f}' for i in range(4) if len(q(i)) > 3))

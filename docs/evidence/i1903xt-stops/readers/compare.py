"""compare.py PAIR_OURS PAIR_BASE: this wave against the blood-route plays of the other set (pair.py's output): Arc Lightning, Lightning Bolt and deaths by Fisher's exact test, the fight's length by a permutation test of the medians, and the casts against the stored logs (1 of 174 Arc Lightnings, 55 of 422 Lightning Bolts)."""
import ast, re, random, statistics as S, sys
from fisher import fisher
def read(f):
    out = []
    for x in open(f):
        m = re.match(r"(\w\w) run (\d+) blood (?:fight ([\d.]+) s|fight not ended) .* deaths (\d+) (\{.*\})", x)
        if m: out.append((float(m[3]) if m[3] else None, int(m[4]), ast.literal_eval(m[5])))
    return out
a, b = read(sys.argv[1]), read(sys.argv[2]); t = lambda v, k: sum(x[2].get(k, 0) for x in v)
print('plays', len(a), len(b))
for k, logs in (('Arc', (1, 174)), ('Bolt', (55, 422))):
    o, w = (t(a, k + ' done'), t(a, k)), (t(b, k + ' done'), t(b, k))
    print(k, 'completed: ours %d/%d, base %d/%d' % (*o, *w), 'p %.4g' % fisher(*o, *w), 'stored logs %d/%d' % logs, 'p %.4g' % fisher(*o, *logs))
da, db = sum(x[1] > 0 for x in a), sum(x[1] > 0 for x in b); print('plays with a death', da, len(a), db, len(b), 'p %.4g' % fisher(da, len(a), db, len(b)))
x, y = [v[0] for v in a if v[0]], [v[0] for v in b if v[0]]; d = S.median(x) - S.median(y); random.seed(1); z = x + y; hit = 0; N = 20000
for _ in range(N): random.shuffle(z); hit += abs(S.median(z[:len(x)]) - S.median(z[len(x):])) >= abs(d) - 1e-9
print(f"fight: ours n {len(x)} median {S.median(x):.1f} worst {max(x):.1f}, base n {len(y)} median {S.median(y):.1f} worst {max(y):.1f}, difference {d:.1f} s, p {(hit + 1) / (N + 1):.4g}")

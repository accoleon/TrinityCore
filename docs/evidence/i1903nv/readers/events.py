"""events.py: how often the health of a member reaches nothing (a death, or a save such as Purgatory), by the damage that came to it: seconds, events, and their rate against the mean square and mean fourth power of the loss beyond the healing."""
import replay as R, collections as C
for sets in (('nb', 'mj'), ('no',)):
    for role in 't', 'o':
        edges = [0, .1, .2, .3, .4, 9] if role == 't' else [0, .02, .04, .06, .1, 9]; B = C.defaultdict(lambda: [0, 0, 0.0, 0.0])
        for f in R.load(*sets):
            if f['spec'] != 'Blood': continue
            n = int(R.until(f)); ev = [x for x in f['deaths'][:1] + f['saved'] if (x[1] == 't') == (role == 't') and 0 <= x[0] <= n + 1]
            for m, (l, h, q) in f['by'].items():
                if (m[0] == 't') != (role == 't'): continue
                q = q or (1.75e6 if role == 't' else 1e6); raw = f['t_raw'] if role == 't' else l
                for i in range(4, n):
                    r = sum(raw[i - 4:i + 1]) / 5 / q; x = max(0, sum(l[i - 4:i + 1]) / 5 - sum(h[i - 4:i + 1]) / 5) / q; b = B[next(j for j in range(5) if r < edges[j + 1])]; b[0] += 1; b[2] += x * x; b[3] += x ** 4
            for x in ev[:1]:
                i = min(int(x[0]), len(f['t_raw']) - 1); src = f['t_raw'] if role == 't' else f['by'][next(m for m in f['by'] if m[0] == x[1])][0]; r = max(sum(src[max(0, i - 4 - k):i + 1 - k]) / 5 for k in (0, 1, 2)) / (1.75e6 if role == 't' else 1e6)
                if role == 't': B[next(j for j in range(5) if r < edges[j + 1])][1] += 1
                else: B['events'][1] += 1
        print('+'.join(sets), 'tank' if role == 't' else 'others'); [print(f'   {edges[j]}-{edges[j + 1]}' if j != 'events' else '   all', b[0], 's, events', b[1], '| sum of squares %.3f, fourth powers x 100 %.4f' % (b[2], b[3] * 100)) for j, b in sorted(B.items(), key=str)]

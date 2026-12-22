"""entries.py: per creature entry, the raw damage a creature-second at +24 on the members beside the tank (and on the tank, over the specialization's raw share) in ours and in the logs, beside the stored row."""
import collections as C
import replay as R
T = C.defaultdict(lambda: C.defaultdict(lambda: [0.0, 0.0, 0.0]))
for f in R.F:
    if not R.clean(f): continue
    k = R.mult(f['level']) / R.mult(24); end = min([d[0] for d in f['deaths']] + [len(f['t_raw'])]); g = ('log ' if f['src'] == 'ref' else '') + f['spec']; full = end >= len(f['t_raw'])
    if not full: continue    # the per-entry sums run over the whole fight
    for l in f['life'].values(): T[l[2]][g][0] += max(0, min(end, l[1]) - max(0, l[0])) * k
    here = {l[2] for l in f['life'].values()}
    for e in here: T[e][g][1] += f['o_hits'][e]; T[e][g][2] += f['hits'][e] / R.KIT[R.of(f)][0]
if __name__ == '__main__':
    print('entry | row others, tank | group: creature-seconds, others, tank (k a second at +24)')
    for e, G in sorted(T.items()):
        if e in R.SEED and sum(v[0] for v in G.values()) > 200: print(e, '|', *(round(x / 1e3) for x in R.SEED[e][::-1]), '|', ' ; '.join(f'{g}: {v[0]:.0f}s {v[1] / v[0] / 1e3:.0f} {v[2] / v[0] / 1e3:.0f}' for g, v in sorted(G.items()) if v[0] > 40))

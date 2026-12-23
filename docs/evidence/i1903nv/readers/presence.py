"""presence.py: the others' part of the chance, recorded over projected, in the gathers that hold a creature of an entry and in those that do not; and the entry's own damage on the others against its row, of what all rows are off by."""
import pickle, replay as R
T = R.lib('tree'); ALL = R.load('no', 'nb', 'mj'); R.health(ALL); ent = pickle.load(open(R.W + '/ent.pkl', 'rb'))
own = {s: {e: sum(v[1] for (x, sp), v in dm.items() if x == e) / max(sec[e], 1) for e in R.SEED} for s, sec, dm in ent}; secs = {s: sec for s, sec, dm in ent}
off = {s: sum(own[s][e] * secs[s][e] for e in R.SEED if R.SEED[e][1]) / sum(R.SEED[e][1] * secs[s][e] for e in R.SEED if R.SEED[e][1]) for s in own}; print('all rows, recorded over the row', {s: round(v, 2) for s, v in off.items()})
for e in (250478, 245146, 245855, 241876, 241869, 241911, 241816, 241813):
    out = []
    for name, S in (('nb+mj', ('nb', 'mj')), ('no', ('no',))):
        a = [0, 0.0, 0.0]; b = 0
        for f in ALL:
            if f['src'] not in S or not R.judged(f) or not any(t[1] == e for t in R.targets(f)): continue
            T.constants(1, 1, 1, 1e9); o = R.project(T, f)[1]; m = R.measured(f); a[0] += 1; a[1] += m[1]; a[2] += o[1]; b += bool(f['deaths'])
        out.append(f'{name}: {a[0]} gathers, {b} with a death, squares {a[1]:.3f} of {a[2]:.3f} = {a[1] / max(a[2], 1e-9):.2f}')
    print(e, '| row %.0fk, recorded' % (R.SEED[e][1] / 1e3), ' '.join(f'{s} {own[s][e] / 1e3:.0f}k' for s in ('no', 'nb', 'mj')), '|', ' | '.join(out))

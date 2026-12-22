"""fifteen.py: the 15 gathers whose first death i1903in counts under the Avatar's pack (causes.txt), one line each: how far the members stood at the tag and
at the first tombs, the tank's tomb, each Pulverize hit up to the first death (T: entombed as it was cast or later in the cast), the first death, the wipe."""
from afights import *
L = [('p6', s, sp) for s, sp in (('vb', '65'), ('vd', '65'), ('vd', '86'), ('ve', '65'), ('vf', '86'), ('wa', '65'))] + \
    [('p5', s, sp) for s, sp in (('va', '86'), ('vb', '65'), ('vb', '86'), ('vc', '65'), ('vc', '86'), ('vd', '65'), ('wa', '65'), ('wc', '65'), ('we', '65'))]
have = {}
for st in ('p5', 'p6'):
    for f in fights(st): have.setdefault((st, f['s'], str(f['spawn'])[-2:]), []).append(f)
C = collections.Counter()
for k in L:
    for f in have.get(k, [])[:1]:
        B = {m: g for g, m in f['M'].items()}; at = lambda m, t: f['pos'](B[m], t)
        near = lambda t: sorted(round(dist(at(m, t), at('Brew', t))) for m in B if m != 'Brew' and at(m, t))
        dd = [d for d in f['deaths'] if d[0] > -8]; td, md = dd[0] if dd else (999, '-')
        v = f['vol'][0] if f['vol'] else None; hits = []
        for t, sp, xy, d in f['ecasts']:
            if sp != PULV: continue
            for r in f['taken']:
                if r[3] == PULV and t < r[0] < t + 7:
                    held = any(x[3] == TOMB and x[1] == r[1] and t - 2.5 < x[0] < t + 4.2 for x in f['taken'])
                    hits.append(f"{r[1]}{'(T)' if held else ''} {100 * (r[4] + r[5]) / r[7]:.0f}%@{r[0]:.0f}{'!' if r[8] else ''}")
        killed = [h for h in hits if '!' in h and abs(float(re.search('@(\\d+)', h)[1]) - td) < 1.5]
        tankhit = [h for h in hits if h.startswith('Brew(T)') and 0 <= td - float(re.search('@(\\d+)', h)[1]) <= 6]
        wait = near(0)[1] > 25      # the wait asks two damage dealers within 25 yd
        cause = 'Pulverize kills a held member' if killed and '(T)' in killed[0] else 'Pulverize kills a free member' if killed else 'the tank is entombed and stunned by Pulverize' if tankhit and md == 'Brew' else 'a member away from the tank, by drawn creatures' if td < 12 else 'entombed, Tomb and Rumbling Ward'
        C[cause, 'party behind at the tag' if wait else 'party there'] += 1
        mx = collections.Counter()
        for r in f['taken']:
            if r[1] == md and td - 8 <= r[0] <= td + .1: mx[KIND.get(r[2], r[2]) if r[2] else 'Stagger' if r[3] == 124255 else r[3], {PULV: 'Pulverize', TOMB: 'Tomb', 0: 'swing'}.get(r[3], r[3])] += 100 * r[4] / r[7]
        print(f"{k[0]} {k[1]} +{f['lv']} pull {'20' if k[2] == '65' else '21'} | yd at the tag {near(0)} first tombs {near(v['land']) if v else '-'} tank held {v['held'].get('Brew', 0) if v else 0:.0f} s, hp there {hpat(f, 'Brew', v['land']) if v else 0:.0f} | Pulverize {hits} | first death {md} at {td:.0f} s by {[f'{a} {b} {x:.0f}%' for (a, b), x in mx.most_common(3)]}; dead {[(round(a), m) for a, m in f['deaths'] if a > -8]} wipe {f['wipe'] and round(f['wipe'])} | {cause}{', party behind at the tag' if wait else ''}")
for k, n in C.most_common(): print(n, *k, sep=' | ')

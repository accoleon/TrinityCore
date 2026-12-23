"""refit.py [row]: kits.py's measures of the two healers' and tanks' rows by archive, key and party, with the entry row of 241816 as stored or as refitted."""
import sys, collections as C, replay as R, kits as K
if 'row' in sys.argv: R.SEED[241816] = R.SEED[245752] = (78086, 80000)
G = C.defaultdict(list)
for f in R.F:
    if not R.clean(f) or len(f['life']) < 4: continue
    s = f['src']; era = 'log' if s == 'ref' else 'now' if s in ('kt', 'mj') else 'before'
    for k in ((f['spec'], era, 'all'), (f['spec'], era, s, f['level']), *(((f['spec'], era, s, 'party ' + f['group'][-2:]),) if s == 'mj' else ())): G[k].append(f)
for k, v in sorted(G.items(), key=str):
    m = K.measure(v); print(*k, f"| n {m['n']} s {m['sec']} | tank raw {m['raw']:.2f} reach {m['reach']:.2f} own {m['own']:.2f} own/dmg {m['own_dmg']:.3f} spread {m['spread']:.2f} | others reach {m['other']:.2f} spread {m['ospread']:.2f} | heal {m['heal'] / 1e3:.0f} max {m['healmax'] / 1e3:.0f}")

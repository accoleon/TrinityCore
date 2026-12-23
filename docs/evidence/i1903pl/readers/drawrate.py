"""drawrate.py: gathers with nothing beside them: the damage a second before the stand over the curve's at the creatures fighting then, by the seconds left to the stand and by the creatures; beside a fight: over the curve on every creature fighting."""
import base as B, collections as C
R = B.R
for sets in (('nb', 'mj'), ('no',)):
    for want in ('alone', 'beside'):
        G = C.defaultdict(lambda: [0, 0.0, 0.0])
        for f in R.load(*sets):
            if f['o'].get('free') or f['deaths']: continue
            T = R.targets(f); d = f['d']; drawn = [t[5] for t in T if not t[6]]
            if not drawn or any(t[6] for t in T) != (want == 'beside'): continue
            stand = max(13.0, max(drawn) + 4); L = [l for l in f['life'].values() if l[2] in R.SEED]
            for s in range(0, min(int(stand), len(f['dmg']))):
                n = sum(1 for l in L if l[0] <= s < l[1]); m = sum(1 for l in L if l[0] <= s < l[1] and l[0] < 0)
                if not n: continue
                x = f['dmg'][s]; y = d['d1'] * n ** d['aoe_exp']; z = d['d1'] * m ** d['aoe_exp'] if m else 0
                for k in ('all', 'left ' + ('0-4' if stand - s <= 4 else '4-8' if stand - s <= 8 else '8-16' if stand - s <= 16 else '16+'), 'n ' + ('1-4' if n < 5 else '5-7' if n < 8 else '8-11' if n < 12 else '12+'), 'gather ' + R.band(R.size(f)), f"+{f['level']}"):
                    G[k][0] += 1; G[k][1] += x; G[k][2] += y
        print('==', '+'.join(sets), want); [print(f'{k:14} {v[0]:5} s | {v[1] / v[2]:.2f}') for k, v in sorted(G.items())]

"""route.py: the reference route's gathers (i1903ky/reference-pulls.md: its creatures, their first contacts, its pulls) for our party (Blood, Holy Paladin, Subtlety, Arms, Elemental; its rows and its seeded damage):
the prefix of pulls the projection takes at +20 and +24, and the chance with each further pull. Fresh: nothing left over from the gather before; major cooldowns ready on the first gather and 100 s after the last stand."""
import re, sys
import replay as R
NAME = {'Thornclaw Gatherer': 241813, 'Keen-Eyed Striker': 241816, 'Territorial Matriarch': 241808, 'Curious Yearling': 241809, 'Earthwhisper Tender': 241814, 'Spirit of Hunger': 245855, 'Frostfang': 241874, 'Frigid Mauler': 241872, 'Glacial Revenant': 241911, 'Terra Rumbler': 241876,
        'Avatar of Determination': 241869, 'Grizzled Warbringer': 245146, 'Bonded Beasttamer': 245190, 'Ruthless Totemcaller': 245143, 'Loyal Saberfang': 245145, 'Stormbound Mystic': 245139}
SHORT = {v: ''.join(w[0] for w in re.split('[ -]', k)) if k.count(' ') else k for k, v in NAME.items()}
rows = []
for line in open(R.TREE / 'docs/evidence/i1903ky/reference-pulls.md'):
    c = [x.strip() for x in line.split('|')]
    if len(c) == 7 and re.match(r'[\d.]+$', c[0]) and c[2] in NAME and c[5].isdigit(): rows.append((float(c[0]), NAME[c[2]], int(c[5])))
rows.sort(); gathers = []
for r in rows:
    if gathers and r[0] - gathers[-1][-1][0] <= 16: gathers[-1].append(r)
    else: gathers.append([r])
base, tree = R.libs(); D = R.D
def chance(cr, key, first, ready, L=tree):
    k = R.mult(key) / R.mult(24); t0 = min(c[0] for c in cr); T = [y for a, e, _ in cr for y in (R.HP.get((False, e)) or R.HP.get((True, e)), e, R.SEED[e][0], R.SEED[e][1], a - t0, 0.0)]
    for i in range(len(cr)):
        for j in (0, 2, 3): T[6 * i + j] *= k
    draw = max(13.0, max(c[0] for c in cr) - t0 + 4); K, H = R.KIT['Blood'], R.HEALER['Blood']; K = K if R.SEED[241816][1] < 1e5 else (*K[:5], .90)
    b = [1.0, 1.45e6, K[1], 1.0, *K[2:6], 0.0]
    for q in (1.07e6, 1.0e6, 1.0e6, 1.0e6): b += [0.0, q, H[1] / 4, 1.0, 0, 0, 0, H[2], 0]
    p = [draw, 1.033e6, .45, float(first), .5, ready, H[0] * 1.05e6 , ready, k]; o = (D * 5)(); a = lambda v: (D * len(v))(*v)
    return L.project(len(cr), a(T), 5, a(b), a(p), o), list(o)
if __name__ == '__main__':
    for new in (False, True):
        R.rows(new); print('with the rows of the ' + ('tree' if new else 'base'))
        print('gather at s, creatures | key | taken: pulls, creatures, chance (limit 40), kill | each prefix: last pull:creatures:chance | first refused pull: its creatures, whose chance is the larger'); last = -999
        for i, g in enumerate(gathers):
            pulls = []
            for _, _, n in g:
                if n not in pulls: pulls.append(n)
            ready = 1.0 if i == 0 or g[0][0] - last >= 100 else 0.0; last = g[0][0]
            for key in (20, 24):
                out = []; taken = None; refused = None
                for n in range(1, len(pulls) + 1):
                    cr = [c for c in g if c[2] in pulls[:n]]; p, o = chance(cr, key, i == 0, ready); out.append(f'{pulls[n - 1]}:{len(cr)}:{p * 100:.0f}%')
                    if refused is None and (p <= .40 or n == 1): taken = (pulls[:n], len(cr), p, o[2])
                    elif refused is None: refused = (pulls[n - 1], [SHORT[c[1]] for c in g if c[2] == pulls[n - 1]], 'tank' if o[0] > o[1] else 'others')
                print(f"{g[0][0]:.0f} {len(g)} | +{key} | {','.join(map(str, taken[0]))} = {taken[1]}, {taken[2] * 100:.0f}%, {taken[3]:.0f} s{' FORCED' if taken[2] > .4 else ''} | {' '.join(out)} | {'-' if refused is None else f'{refused[0]}: ' + ' '.join(refused[1]) + ', ' + refused[2]}")

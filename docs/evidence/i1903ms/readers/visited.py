"""visited.py: the first gather of the route at +24 with the patrolling Spirit of Hunger that walks into it at second 27 with a chance of 1, .4 and 0: base and tree rows."""
import replay as R, route as T
g = T.gathers[0]
for new in (False, True):
    R.rows(new)
    for n in (2, 3, 4, 5):
        cr = [c for c in g if c[2] in range(1, n + 1)]; a = T.chance(cr, 24, True, 1.0)[0]; b = T.chance(cr + [(g[0][0] + 27, 245855, 0)], 24, True, 1.0)[0]
        print('tree' if new else 'base', f'pulls 1 to {n}, {len(cr)} creatures: alone {a:.2f}, with the Spirit {b:.2f}, at 40 percent {.6 * a + .4 * b:.2f}')

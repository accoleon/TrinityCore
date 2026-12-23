"""fitdraw.py: DRAW_DAMAGE_SHARE from 0 to 0.8: both constants of the chance refitted on one set, the likelihood on the other; the kill time seen over projected."""
import base as B, facts as F, importlib.util as iu, statistics as S, kills
R = B.R; s = iu.spec_from_file_location('nvfit', B.TREE / 'docs/evidence/i1903nv/readers/fit.py'); src = (B.TREE / 'docs/evidence/i1903nv/readers/fit.py').read_text().replace("base = R.lib('base', '88ea960363c')", ''); N = {}; exec(compile(src.split("if __name__")[0], 'fit', 'exec'), N)
A = N['A']
for v in (0, .2, .3, .4, .5, .6, .8):
    L = F.lib(f'd{v}', sub=[('DRAW_DAMAGE_SHARE = 0.4', f'DRAW_DAMAGE_SHARE = {v}')]); X = {k: N['sums'](L, F) for k, F in A.items()}; r = []
    for i, who, name, now in ((0, 't', 'tank', 1.1), (1, 'o', 'others', 7.75)):
        for a, b in (('nb+mj', 'no'), ('no', 'nb+mj')): k = N['best'](X[a], i, who); r.append(f"{name} fit {a} {k:.2f} ll there {N['ll'](X[a], i, who, k):.1f} on {b} {N['ll'](X[b], i, who, k):.1f}")
        r.append(f"constant kept ll {N['ll'](X['nb+mj'] + X['no'], i, who, now):.1f}")
    L.constants(1.1, 7.75, .5, 1.0)
    q = sorted(e / p for st in (('nb', 'mj'), ('no',)) for f, p, e in kills.rows(L, st) if R.size(f) >= 8); print(f'{v:.1f} | ' + ' | '.join(r) + f' | 8 and more: kill seen over projected {q[len(q) // 2]:.2f} ({q[len(q) // 4]:.2f}-{q[3 * len(q) // 4]:.2f})')

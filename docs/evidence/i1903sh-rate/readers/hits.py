"""Every volley of one spell (events of one spell of one spec within GAP s): second, creatures struck, damage, the largest auras of its member on. hits.py DB ROUTE SPEC SPELLNAME GAP AURA,AURA"""
from aur import *
def vol(s, spec, name, gap, au, W_=W):
    nm = lambda i: SPELLS.names.get(i) or SPELLS.name(i)
    out = []
    for d in s.dmg:
        if d[1] == spec and 0 <= d[0] < W_ and nm(d[2]) == name:
            if out and d[0] - out[-1][0] <= gap: out[-1][1].add(d[4]); out[-1][2] += d[3]; out[-1][3] += 1; out[-1][5] += d[6]
            else: out.append([d[0], {d[4]}, d[3], 1, d[2], d[6]])
    return [(t, len(g), a, n, [x for x in au[1] if up(au[0].get(x), t - .05)], cr) for t, g, a, n, sp, cr in out]
if __name__ == '__main__':
    db, route, spec, name, gap = sys.argv[1:6]; A = [int(x) for x in sys.argv[6].split(',')] if len(sys.argv) > 6 and sys.argv[6] else []
    S = [('log', load_ref(route), ref_au(route)[spec])] + [(s.name, s, our_au(db, s)[spec]) for s in load_ours(db, route)]
    print('auras', [(a, SPELLS.name(a)) for a in A])
    for lab, s, au in S:
        V = vol(s, spec, name, float(gap), (au, A))
        print(f'-- {lab}: {len(V)} volleys, {sum(v[2] for v in V)/1e6:.1f} M'); g = C.defaultdict(list)
        for v in V: g[(min(v[1], 12) // 2 * 2, tuple(v[4]))].append(v)
        for k in sorted(g): print('   creatures', f'{k[0]}+', 'auras', k[1], 'n', len(g[k]), 'k a volley %.0f' % (sum(v[2] for v in g[k]) / len(g[k]) / 1e3), 'k a hit %.1f' % (sum(v[2] for v in g[k]) / sum(v[3] for v in g[k]) / 1e3), 'hits/creature %.1f' % (sum(v[3] for v in g[k]) / sum(v[1] for v in g[k])))

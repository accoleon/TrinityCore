"""Damage a second of each member in each boss fight, log and ours, and the health the bosses lost; `boss.py DB [LOG]`. A fight runs from the first to the last blow on the boss;
only the last fight of a boss with nobody dead in it counts for ours, and the fights that ended in a kill."""
from sh import *
import statistics as st
BOSS = {241812: 'The Hoardmonger', 244100: 'Sentinel of Winter', 244889: 'Loa Speaker Nanea', 246404: 'Nalorakk'}
def fights(s):
    """boss entry -> (first blow, last blow, damage taken); a gap of 25 s without a blow parts two pulls, the last one counts"""
    hit = C.defaultdict(list)
    for d in s.dmg:
        if d[0] >= 0 and d[3] > 0 and s.ent.get(d[4]) in BOSS: hit[s.ent[d[4]]].append((d[0], d[3]))
    out = {}
    for e, l in hit.items():
        a = l[0][0]; n = 0; p = a
        for t, x in l:
            if t - p > 25: a = t; n = 0
            n += x; p = t
        out[e] = (a, p, n)
    return out
def clean(s, w): return not any(a < w[1] and z > w[0] for a, z, _ in s.dead)
def member(s, w):
    """damage a second by specialization within a fight, all targets, and that on the boss only"""
    n = max(w[1] - w[0], 1); D = C.Counter(); B = C.Counter()
    for d in s.dmg:
        if w[0] <= d[0] <= w[1]:
            D[d[1]] += d[3] / n
            if s.ent.get(d[4]) in BOSS: B[d[1]] += d[3] / n
    return D, B
def main(db, logs=('blood', 'blood24')):
    O = load_ours(db, 'blood')
    for e, name in BOSS.items():
        F = [(s, fights(s)[e]) for s in O if e in fights(s)]
        F = [(s, w) for s, w in F if clean(s, w) and w[2] > .9 * max(x[1][2] for x in F)]
        if not F: print(name, 'no fight'); continue
        M = [member(s, w) for s, w in F]; dur = [w[1] - w[0] for _, w in F]
        print(f'\n## {name}: ours {len(F)} fights, median {st.median(dur):.0f} s ({min(dur):.0f}-{max(dur):.0f}), health {st.median(w[2] for _, w in F)/1e6:.1f} M')
        for l in logs:
            L = load_ref(l); w = fights(L).get(e)
            if not w: continue
            D, B = member(L, w); print(f'  against {L.route}: {w[1]-w[0]:.0f} s, health {w[2]/1e6:.1f} M, k a second all targets log/ours ratio | on the boss')
            for q in sorted(D, key=lambda q: -D[q]):
                o, p = st.median(m[0][q] for m in M), st.median(m[1][q] for m in M)
                print(f'    {q:22} {D[q]/1e3:6.0f} {o/1e3:6.0f} {o/D[q]:5.2f} | {B[q]/1e3:6.0f} {p/1e3:6.0f} {p/max(B[q],1):5.2f}')
            print(f'    {"party":22} {sum(D.values())/1e3:6.0f} {st.median(sum(m[0].values()) for m in M)/1e3:6.0f} {st.median(sum(m[0].values()) for m in M)/sum(D.values()):5.2f} | {sum(B.values())/1e3:6.0f} {st.median(sum(m[1].values()) for m in M)/1e3:6.0f} {st.median(sum(m[1].values()) for m in M)/sum(B.values()):5.2f}')
if __name__ == '__main__': main(sys.argv[1], sys.argv[2].split(',') if len(sys.argv) > 2 else ('blood', 'blood24'))

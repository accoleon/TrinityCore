"""summary.py ROUNDS.pkl: medians per key level (i1903hm's table)."""
import sys, pickle, statistics as st
R = pickle.load(open(sys.argv[1], 'rb'))
def m(v):
    v = [x for x in v if x is not None]
    return '-' if not v else f"{st.median(v):.0f} ({min(v):.0f}-{max(v):.0f}) n={len(v)}"
for lv in (20, 24):
    P = {s: x for s, x in R.items() if x['level'] == lv}
    H = {s: x['H'][0][1] for s, x in P.items() if x['H']}
    print(f"== +{lv} ({len(P)} parties): finished {sum(bool(x['comp']) for x in P.values())}")
    print(' p12 dead', m([x['p12'] for x in P.values()]))
    print(' deaths to it', sorted(x['d12'] for x in P.values()))
    print(' wipes before Hoardmonger', sum(sum(w[0] < H.get(s, 9e9) for w in x['wipes']) for s, x in P.items()))
    print(' Hoardmonger pulled', m(list(H.values())))
    print(' p12 to pull', m([H[s] - P[s]['p12'] for s in H if P[s]['p12']]))
    pulls = [e for x in P.values() for e in x['H']]
    print(' Hoardmonger killed', sum(any(e[3] == 'kill' for e in x['H']) for x in P.values()), 'parties of', sum(bool(x['H']) for x in P.values()), 'that pulled;', sum(e[3] == 'kill' for e in pulls), 'of', len(pulls), 'pulls')
    print(' Sentinel', [(s, round(e[1]), e[3], round(e[2])) for s, x in P.items() for e in x['S']])
    print(' Nalorakk forces', m([x['forces'] for x in P.values()]), ' deaths', m([len(x['deaths']) for x in P.values()]), ' wipes', m([len(x['wipes']) for x in P.values()]), ' window', m([x['end'] for x in P.values()]))

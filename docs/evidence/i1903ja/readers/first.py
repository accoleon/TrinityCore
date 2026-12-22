"""First start of every cast after the first damage between the creature and the players (either way), and the wait of ours on the engage row. Retail: the 24 runs that hold the damage on enemies.
Usage: first.py RETAIL.json OURS.json"""
import collections as C, json, sys, casts_lib as L
R, O = (json.load(open(f)) for f in sys.argv[1:3])
def collect(D, ours):
    out, inter = C.defaultdict(list), C.defaultdict(list)
    for x in D['units']:
        if x['entry'] not in L.NAME or not D['runs'][x['run']]['hits']: continue
        beg = {c[1] for c in x['casts'] if c[2] == 'begin'}
        ev = [(c[0], c[1]) for c in x['casts'] if c[1] in L.SP and (c[2] == 'begin' or c[1] not in beg) and (ours or c[1] not in {v[0] for v in L.INST.values()} or 1)]
        ins = {v[0]: h for h, v in L.INST.items()}
        if ours: ev += [(h[0], L.INST[h[1]][0]) for h in x['hits'] if h[1] in L.INST]
        dmg = sorted([h[0] for h in x['hits']] + ([d[0] for d in x['dealt']] if ours else [x['taken'][0]] if x['taken'][0] is not None else []))
        S = L.life(x)
        for lo, hi in (S if ours else S[:1]):
            d = [t for t in dmg if lo <= t <= hi]
            if not d or hi - lo < 8: continue
            for s in {e[1] for e in ev}:
                t = [e[0] for e in ev if e[1] == s and lo <= e[0] <= hi]
                if t: out[x['entry'], s].append(min(t) - d[0])
    return out
A, B = collect(R, False), collect(O, True)
print('| creature | cast | first start after the first damage, retail | ours | ours/retail |\n|---|---|---|---|---|')
for k in sorted(A):
    if len(A[k]) > 9: print(f'| {L.NAME[k[0]]} | {L.SP[k[1]]} | {L.show(A[k])} | {L.show(B[k])} | {L.q(B[k],.5)/L.q(A[k],.5) if B[k] and L.q(A[k],.5) > .5 else 0:.2f} |')
if len(sys.argv) > 3:
    for k in A: print(L.NAME[k[0]], L.SP[k[1]], 'retail', sorted(C.Counter(round(v) for v in A[k]).items()), 'ours', sorted(C.Counter(round(v) for v in B[k]).items()))

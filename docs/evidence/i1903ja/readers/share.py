"""What our creatures' hits on the parties amount to, before the members' own reductions, by creature and spell; and the hits a second of the creature's fight on both sides.
Usage: share.py RETAIL.json OURS.json LEVEL"""
import collections as C, json, sys, casts_lib as L
R, O = (json.load(open(f)) for f in sys.argv[1:3]); lev = int(sys.argv[3])
def tot(D, ours):
    amt, n, sec, tk = C.Counter(), C.Counter(), C.Counter(), C.Counter(); 
    for x in D['units']:
        if x['level'] != lev or not x['entry']: continue
        for lo, hi in L.life(x): sec[x['entry']] += hi - lo
        for h in x['hits']:
            a = (h[10] + (h[4] or 0) if h[1] == 1 else h[10]) if ours else h[4] or 0
            if ours and h[7] == 0: a = 0
            amt[x['entry'], h[1]] += a; n[x['entry'], h[1]] += 1; tk[x['entry'], h[1]] += h[5]
    return amt, n, sec, tk
a, b = tot(R, False), tot(O, True); T = sum(b[0].values()); K = sum(b[3].values()); names = {x['entry']: x.get('name') for x in R['units']}
print(f'all creatures: before armor {T/1e6:.0f}M, landed on health {K/1e6:.0f}M'); print('| creature | spell | share of what our members took | of the health lost | hits a second of its fight, retail | ours | ratio |\n|---|---|---|---|---|---|---|')
for k, v in b[0].most_common(60):
    if v / T < .002: break
    r = a[1][k] / a[2][k[0]] if a[2][k[0]] else 0; o = b[1][k] / b[2][k[0]]
    print(f'| {names.get(k[0], k[0])} | {k[1]} | {100*v/T:.1f}% | {100*b[3][k]/K:.1f}% | {r:.3f} (n {a[1][k]}) | {o:.3f} (n {b[1][k]}) | {o/r if r else 0:.2f} |')

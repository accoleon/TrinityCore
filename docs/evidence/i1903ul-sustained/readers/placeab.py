"""One place outside the bursts: seconds by creatures struck and by phase of the place, and every ability's hits a minute, damage a hit and a second. placeab.py DB SPEC PLACE"""
from out import *
spec, pl = sys.argv[2], sys.argv[3]; L = [s for s in logs(spec) if pl in s.places]
Q = []
for S in ([s for s in L if s.name == MAIN[0]], [s for s in L if s.name == MAIN[1]], L, ours(sys.argv[1])):
    n = 0; b_ = C.Counter(); h = C.Counter(); a = C.Counter(); te = C.Counter()
    for s in S:
        o = {x: v for x, v in seconds(s, spec).items() if v[0] == pl}; n += len(o); b_.update(v[1] for v in o.values())
        for d in s.dmg:
            if d[1] == spec and int(d[0]) in o: h[SPELLS.name(d[2])] += 1; a[SPELLS.name(d[2])] += d[3]; te[s.ent.get(d[4])] += d[3]
    Q.append((n, b_, h, a, len(S), te))
print(pl, spec, 'seconds a key', [round(q[0] / q[4]) for q in Q], 'share by creatures', [{BINS[k][0]: round(v / q[0], 2) for k, v in sorted(q[1].items())} for q in Q]); print('damage by creature', [{k: round(v / sum(q[5].values()), 2) for k, v in q[5].most_common(4)} for q in Q])
for ab in sorted(set(Q[2][3]) | set(Q[3][3]), key=lambda x: -max(q[3][x] / max(q[0], 1) for q in Q))[:16]:
    print(f'  {ab[:24]:24}', ' '.join(f'{q[2][ab] * 60 / max(q[0], 1):6.1f}' for q in Q), '|', ' '.join(f'{q[3][ab] / max(q[2][ab], 1) / 1e3:6.1f}' for q in Q), '|', ' '.join(f'{q[3][ab] / max(q[0], 1) / 1e3:6.1f}' for q in Q))

"""Buffs that three and more specializations hold in the logs and ours hold much less, or the other way round: share of the member's blow seconds of the whole key. party.py DB"""
from held import *
P = C.defaultdict(dict)
for spec in BIG:
    for i, S in enumerate((logs(spec), ours(sys.argv[1]))):
        n = 0; c = C.Counter()
        for s in S:
            a, _ = act(s, spec); n += len(a)
            for v in a.values(): c.update(v)
        for k, v in c.items(): P[k].setdefault(spec, [0, 0])[i] = 100 * v / n
for k, v in sorted(P.items(), key=lambda x: -sum(abs(a - b_) for a, b_ in x[1].values())):
    if sum(abs(a - b_) >= 8 for a, b_ in v.values()) >= 3: print(f'{k} {SPELLS.name(k)[:34]:34}', ' '.join(f'{q.split("-")[1][:5]} {a:.0f}/{b_:.0f}' for q, (a, b_) in v.items()))

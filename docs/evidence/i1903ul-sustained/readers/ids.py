"""The ids behind a buff's name on each side: share of a member's blow seconds. ids.py DB SPEC NAME..."""
from held import *
spec = sys.argv[2]
for nm in sys.argv[3:]:
    for lab, S in (('logs', logs(spec)), ('ours', ours(sys.argv[1]))):
        c = C.Counter(); n = 0
        for s in S:
            a, r = act(s, spec); n += len(a)
            for v in a.values():
                for y in v:
                    if SPELLS.name(y) == nm: c[y] += 1
        print(nm, lab, {k: round(100 * v / n, 1) for k, v in c.items()})

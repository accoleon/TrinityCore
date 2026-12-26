"""make_stage.py OUT: eight parties of route log-22980036 at +21 (va to vh, the blocks of i1903uq's set.stage) and six of route 23351536 at +20 (wa to wf, the blocks of i1903tz's
set.stage), all from the entrance."""
import re, sys
A = '/home/accoleon/wowmidnight/stacks/active/'
def blocks(f):
    L = open(A + f).read().split('\n'); prev = 0
    for p in [i for i, l in enumerate(L) if l.startswith('party ')]:
        e = p + 1
        while e < len(L) and L[e].startswith('  '): e += 1
        yield '\n'.join(L[prev:e]); prev = e
def named(b, new):
    n = re.findall(r'^bot (\S+)', b, re.M); assert len(n) == 5, n
    cut = 3 if all(x[-3:-1] == 'tz' for x in n) else 2
    for x in n: b = re.sub(rf'\b{x}\b', x[:-cut] + new, b)
    return b
route = [b for b in blocks('i1903uq/tree/docs/evidence/i1903uq-plus21/set.stage') if 'keystone_route log-22980036' in b]
way = [b for b in blocks('i1903tz/tree/docs/evidence/i1903tz-patrol/set.stage') if 'keystone_route log-23351536' in b]
assert len(route) == 8 and way, (len(route), len(way))
out = [named(route[i], 'v' + c) for i, c in enumerate('abcdefgh')] + [named(way[i % len(way)], 'w' + c) for i, c in enumerate('abcdef')]
open(sys.argv[1], 'w').write('\n\n'.join(out) + '\n')

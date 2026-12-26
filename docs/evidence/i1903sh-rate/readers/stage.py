"""The set of twelve keys from an older set's parties under new names. stage.py SOURCE OUT"""
import re, sys
L = open(sys.argv[1]).read().split('\n'); B = []; start = 0
for e in [i for i, l in enumerate(L) if l.strip().startswith('keystone_route ')]:
    j = e + 1
    while j < len(L) and L[j].startswith('  '): j += 1
    B.append(L[start:j]); start = j
route = lambda b: re.search(r'keystone_route (\S+)', '\n'.join(b)).group(1)
of = {r: [b for b in B if route(b) == r] for r in ('log-23320902', 'log-24460440', 'log-24953478')}
pick = [of['log-23320902'][i % 3] for i in range(5)] + [of['log-24460440'][i % 3] for i in range(4)] + of['log-24953478'][:3]
out = []
for n, b in enumerate(pick):
    suf = 'w' + 'abcdefghijkl'[n]; t = '\n'.join(b)
    names = re.search(r'^party (\S+)', t, re.M).group(1).split(','); old = names[0][-2:]
    assert all(x.endswith(old) for x in names), names
    for x in names: t = re.sub(r'\b%s\b' % re.escape(x), x[:-2] + suf, t)
    out.append(t); print(suf, [x[:-2] + suf for x in names], re.findall(r'keystone \d+ \d+|keystone_route \S+', t))
open(sys.argv[2], 'w').write('# Twelve keys at +20 from the entrance: five of 23320902, four of 24460440 and three of 24953478.\n' + '\n'.join(out) + '\n')

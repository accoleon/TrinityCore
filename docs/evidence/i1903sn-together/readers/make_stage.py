"""The wave's stage file, whole keys from the entrance: six parties of 24460440, three of 23320902 and two of 23351536 at +20, three of route blood at +21.
make_stage.py OUT ROUTE=FILE ... - each route's first party of FILE without a stage line of its own past the entrance, copied under new names."""
import re, sys
def blocks(path):
    lines = open(path).read().split('\n'); start, res = 0, []
    for e in [i for i, l in enumerate(lines) if l.startswith('party ')]:
        stop = e + 1
        while stop < len(lines) and lines[stop].startswith('  '): stop += 1
        res.append((lines[start:stop], lines[e].split(' ', 1)[1].split(','), next(l.split()[1] for l in lines[e:stop] if 'keystone_route' in l))); start = stop
    return res
out, src = sys.argv[1], dict(a.split('=', 1) for a in sys.argv[2:])
LATER = r'  (cooldown|pulls_done|cleared|dead|used) '
text, n = ['# Fourteen whole keys from the entrance.'], 0
for route, copies, level in (('log-24460440', 6, 20), ('log-23320902', 3, 20), ('log-23351536', 2, 20), ('blood', 3, 21)):
    body, names, _ = min((b for b in blocks(src[route]) if b[2] == route), key=lambda b: sum(bool(re.match(LATER, l)) for l in b[0]))
    for _i in range(copies):
        letter = 'abcdefghijklmnop'[n]; n += 1
        block = '\n'.join(l for l in body if not re.match(LATER, l) and not l.startswith('#')).strip('\n')
        block = re.sub(r'^  keystone (\d+) \d+$', rf'  keystone \1 {level}', block, flags=re.M)
        new = {o: re.sub(r'(?:[rs][a-z]|[xz])[a-z]$', '', o)[:9] + 'sn' + letter for o in names}
        assert len(set(new.values())) == 5, new
        for o, v in new.items(): block = re.sub(r'\b%s\b' % o, v, block)
        text += [block, '']
        print(route, level, list(new.values()))
open(out, 'w').write('\n'.join(text) + '\n')

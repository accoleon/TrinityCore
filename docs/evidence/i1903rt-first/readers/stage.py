"""Writes the wave's stage file: ten parties of route 24460440 and four of 24953478, copied from another set's parties under new names."""
import re, sys
src, dst = sys.argv[1:3]
text = open(src).read()
parts = re.split(r'(?m)^(?=# stage-library from-report)', text)
def party(route):
    whole = next(p for p in parts[1:] if 'keystone_route log-' + route in p)
    at = whole.index('keystone_route log-' + route)
    end = whole.find('\n\n', at)
    return whole[:end] if end > 0 else whole
out = ['# Fourteen keys at +20 from the entrance: ten of route 24460440, four of 24953478. The parties of i1903rs under new names.\n\n']
n = 0
for route, count in (('24460440', 10), ('24953478', 4)):
    base = party(route)
    names = re.findall(r'(?m)^bot (\S+)', base)
    assert len(names) == 5 and re.search(r'(?m)^\s*keystone 586 20$', base)
    for _ in range(count):
        copy = base
        for name in names:
            new = name[:-2] + 't' + chr(97 + n)
            assert len(new) <= 12
            copy = re.sub(r'\b' + name + r'\b', new, copy)
        out.append(copy.rstrip() + '\n\n')
        n += 1
open(dst, 'w').write(''.join(out))

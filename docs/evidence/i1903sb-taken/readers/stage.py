"""stage.py LOG_STAGE BLOOD_STAGE OUT: the wave's stage file: fourteen parties of route log-24460440 and two of route blood at +20, copied from two sets under new names."""
import re, sys
logs, blood, out = sys.argv[1:4]
def blocks(path):
    """Every party of a stage file: from the end of the party before it to its keystone_route line."""
    text = open(path).read(); at = 0; found = []
    for m in re.finditer(r'(?m)^party .*(?:\n[ \t]+.*)*', text):
        found.append(text[at:m.end()].strip() + '\n'); at = m.end()
    return found
def pick(path, route):
    return next(b for b in blocks(path) if re.search(r'(?m)^\s*keystone_route ' + route + r'\s*$', b))
text = ['# Sixteen keys at +20 from the entrance: fourteen of route log-24460440, two of route blood.\n']
n = 0
for path, route, count in ((logs, 'log-24460440', 14), (blood, 'blood', 2)):
    base = re.sub(r'(?m)^(\s*keystone 586) \d+$', r'\1 20', pick(path, route)); assert len(re.findall(r'(?m)^\s*keystone 586 20$', base)) == 1; names = re.findall(r'(?m)^bot (\S+)', base); assert len(names) == 5, names
    for _ in range(count):
        copy = base
        for name in names:
            new = (name[:-1] if route == 'blood' else name[:-2]) + 's' + chr(97 + n); assert len(new) <= 12, new
            copy = re.sub(r'\b' + name + r'\b', new, copy)
        text.append(copy); n += 1
open(out, 'w').write('\n\n'.join(text))

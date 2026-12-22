"""replay_diff.py replay.txt: before and after per pull, bellow 6 without a raid cooldown in pulls that reached it, and the bellows left without one next to each other."""
import sys, re
old, new = open(sys.argv[1]).read().split('== new')
def rows(t):
    r = {}
    for l in t.splitlines():
        if ' | ' in l and not l.startswith('bellows'):
            h, b, *o = l.split(' |'); r[h] = (dict(x.split(':') for x in b.split()), o[0].strip() if o else '')
    return r
o, n = rows(old), rows(new); assert o.keys() == n.keys()
print(len(o), 'pulls,', sum(o[k][0] != n[k][0] for k in o), 'with another allocation')
six = [k for k in o if '6' in o[k][0]]; b = {k for k in six if o[k][0]['6'] == '-'}; a = {k for k in six if n[k][0]['6'] == '-'}
print('bellow 6 reached', len(six), '| without one before', len(b), 'after', len(a), '| gained', len(b - a), 'lost', len(a - b))
for name, s in (('gained', b - a), ('lost', a - b), ('without in both', a & b)):
    for k in sorted(s): print(f'{name:16}{k:18}', ' '.join(f'{i}:{v}' for i, v in o[k][0].items()), o[k][1], ' -> ', ' '.join(f'{i}:{v}' for i, v in n[k][0].items()), n[k][1])

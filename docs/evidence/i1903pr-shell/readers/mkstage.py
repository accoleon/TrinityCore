#!/usr/bin/env python3
"""mkstage.py SOURCE [LETTER] > set.stage: the parties of SOURCE (a set.stage), copied as often as the wave needs them, from the entrance, each with names of its own."""
import re, sys
parts, cur, party = [], [], False
for line in open(sys.argv[1]).read().split('\n'):
    # A part ends with its party block.
    if party and line and not line.startswith('  '):
        parts.append(cur); cur, party = [], False
    party = party or line.startswith('party ')
    cur.append(line)
parts.append(cur)
n = 0
for route, copies in (('log-24460440', 4), ('log-23351536', 3), ('log-23320902', 3), ('blood', 2)):
    text = '\n'.join(l for l in next(p for p in parts if any(x == '  keystone_route ' + route for x in p)) if not re.match(r'  (pulls_done|cooldown) ', l)).rstrip('\n')
    names = re.findall(r'^bot (\S+)', text, re.M)
    for copy in range(copies):
        tag = (sys.argv[2] if len(sys.argv) > 2 else 'x') + 'abcdefghijkl'[n]; n += 1; out = text
        for name in names: out = re.sub(r'\b' + name + r'\b', name[:-2] + tag, out)
        print(out)

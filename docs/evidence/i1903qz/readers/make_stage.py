#!/usr/bin/env python3
"""The wave's stage file: 12 parties before the first gather that holds a Stormbound Mystic, from the late parties of i1903qn-totems/set.stage under
new names: 5 of blood, 4 of log-24460440, 2 of log-23320902, 1 of log-24953478."""
import re, pathlib
E = pathlib.Path(__file__).resolve().parents[2]
N = {'blood': 5, 'log-24460440': 4, 'log-23320902': 2, 'log-24953478': 1}
src = {}
text, at = (E / 'i1903qn-totems/set.stage').read_text(), 0
for m in re.finditer(r'(?m)^party .*\n(?:  .*\n?)*', text):
    src.setdefault(re.search(r'keystone_route (\S+)', m[0])[1], text[at:m.end()].lstrip('\n'))
    at = m.end()
out, letter = ['# 12 parties at +20: see readers/make_stage.py.\n\n'], iter('abcdefghijkl')
for route, count in N.items():
    for _ in range(count):
        block, s = src[route], 'qz' + next(letter)
        for n in re.search(r'(?m)^party (.*)$', block)[1].split(','):
            block = re.sub(rf'\b{n}\b', n[:-2][:9] + s, block)
        out.append(block.rstrip('\n') + '\n\n')
(E / 'i1903qz/set.stage').write_text(''.join(out))

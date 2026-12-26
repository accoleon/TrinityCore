#!/usr/bin/env python3
"""The wave's stage file: 12 parties one gather before the first gather whose Stormbound Mystic is left standing off, from i1903qz/set.stage under
new names: 8 of blood (pulls 1 to 29 done), 4 of log-24953478 (pulls 1 to 32 done). Every bot comes before the first
party, so that all are staged before a key starts."""
import re, pathlib
E = pathlib.Path(__file__).resolve().parents[2]
N = {'blood': (8, 29), 'log-24953478': (4, 32)}
src = {}
text, at = (E / 'i1903qz/set.stage').read_text(), 0
for m in re.finditer(r'(?m)^party .*\n(?:  .*\n?)*', text):
    src.setdefault(re.search(r'keystone_route (\S+)', m[0])[1], text[at:m.end()].lstrip('\n'))
    at = m.end()
parties, out, letter = [], ['# 12 parties at +20: see readers/make_stage.py.\n\n'], iter('abcdefghijkl')
for route, (count, done) in N.items():
    for _ in range(count):
        block, s = re.sub(r'pulls_done \d+', f'pulls_done {done}', src[route]), 'yc' + next(letter)
        for n in re.search(r'(?m)^party (.*)$', block)[1].split(','):
            block = re.sub(rf'\b{n}\b', n[:-3][:9] + s, block)
        cut = re.search(r'(?m)^party ', block).start()
        out.append(block[:cut].rstrip('\n') + '\n\n')
        parties.append(block[cut:].rstrip('\n') + '\n\n')
(E / 'i1903qz-carry/set.stage').write_text(''.join(out + parties))

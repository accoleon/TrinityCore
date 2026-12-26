#!/usr/bin/env python3
"""The wave's stage file: 8 parties from the entrance, two of each route; 4 before the Ruthless Totemcallers and 4 before Loa Speaker Nanea, one of
each route. The parties are those of i1903pv-gather/set.stage and i1903pd/way/set.stage under new names."""
import re, pathlib
E = pathlib.Path(__file__).resolve().parents[2]
BEFORE = {'log-24460440': (34, 38), 'log-23351536': (36, 39), 'log-23320902': (35, 39), 'log-24953478': (33, 37)}   # pulls done
src = {}
for f in ('i1903pv-gather/set.stage', 'i1903pd/way/set.stage'):
    for p in re.split(r'(?m)^(?=# stage-library from-report)', (E / f).read_text())[1:]:
        src.setdefault(re.search(r'keystone_route (\S+)', p)[1], []).append(p)
out, letter = ['# 16 parties at +20: see readers/make_stage.py.\n\n'], iter('abcdefghijklmnop')
def add(route, i, done):
    block, s = src[route][i], 'y' + next(letter)
    names = re.search(r'(?m)^party (.*)$', block)[1].split(',')
    for n in names:
        block = re.sub(rf'\b{n}\b', (n[:-2] if len(n) > 6 else n)[:10] + s, block)
    block = block[:block.index('\nparty ')] + re.search(r'(?m)\nparty .*\n(?:  .*\n?)*', block)[0].rstrip('\n') + '\n'
    if done:
        block += f'  cleared 3207,3208\n  pulls_done {done}\n'
    out.append(block + '\n')
for i in (0, 1):
    for r in BEFORE: add(r, i, 0)
for w in (0, 1):
    for r in BEFORE: add(r, w, BEFORE[r][w])
(E / 'i1903qe-totems/set.stage').write_text(''.join(out))

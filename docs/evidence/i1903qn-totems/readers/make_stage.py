#!/usr/bin/env python3
"""The wave's stage file: 8 parties at +20 from the stage files of earlier sets under new names, 2 before the Ruthless Totemcallers and 6 before Loa
Speaker Nanea."""
import re, pathlib
E = pathlib.Path(__file__).resolve().parents[2]
# (route, file, pulls done before the fight)
PLAN = [('log-24460440', 'i1903qe-totems', 34), ('log-23351536', 'i1903qe-totems', 36), ('log-24460440', 'i1903qe-totems', 38), ('log-23351536', 'i1903qe-totems', 39),
        ('log-23320902', 'i1903qe-totems', 39), ('log-24953478', 'i1903qe-totems', 37), ('blood', 'i1903qa', 33), ('log-27677950', 'i1903nd-set', 37)]
def parties(name):
    """Each party of a stage file with its bots' blocks: the text from the end of the party before it."""
    text, out, at = (E / name / 'set.stage').read_text(), [], 0
    for m in re.finditer(r'(?m)^party (.*)\n(?:  .*\n?)*', text):
        out.append((re.search(r'keystone_route (\S+)', m[0]), m[1].split(','), text[at:m.end()])); at = m.end()
    return [(r[1] if r else '', n, b[b.index('# '):] if '# ' in b else b) for r, n, b in out]
out = ['# 8 parties at +20: see readers/make_stage.py.\n\n']
for i, (route, name, done) in enumerate(PLAN):
    _, names, block = next(p for p in parties(name) if p[0] == route or (route == 'log-27677950' and p[1][0].startswith('Flidreitha')))
    first = min(block.index(f'bot {n} ') for n in names)
    head = block.rfind('# stage-library', 0, first)
    block = block[head if head >= 0 else first:]
    for n in names:
        block = re.sub(rf'\b{n}\b', (n[:-2] if len(n) > 6 else n)[:10] + 'n' + 'abcdefgh'[i], block)
    block = re.sub(r'(?m)^  (cleared|pulls_done|keystone_route) .*\n', '', block).rstrip('\n')
    out.append(block + f'\n  keystone_route {route}\n  cleared 3207,3208\n  pulls_done {done}\n\n')
(E / 'i1903qn-totems/set.stage').write_text(''.join(out))

"""make_stage.py SRC.stage OUT: ten parties of route 23320902 and four of 24460440 at +20 with pull 10 done, before the gather that is carried into The Hoardmonger.
The parties, their gear and the recoveries that run are those of the first such party of each route in SRC (i1903rx-bosses/set.stage: xd and xa)."""
import re, sys
P = {}
for b in re.split(r'\n\n(?=\S)', open(sys.argv[1]).read()):
    b = '\n'.join(l for l in b.split('\n') if not l.startswith('#')).strip('\n')
    if (m := re.search(r'\w+x([a-n])\b', b)): P[m.group(1)] = P.get(m.group(1), '') + b + '\n\n'
out = ['# Fourteen parties at +20 one gather before The Hoardmonger: see readers/make_stage.py.', '']
for letter, src in zip('abcdefghijklmn', 'd' * 10 + 'a' * 4):
    out += [re.sub(rf'(?<=\w)x{src}\b', 'y' + letter, P[src]).strip('\n'), '']
open(sys.argv[2], 'w').write('\n'.join(out) + '\n')

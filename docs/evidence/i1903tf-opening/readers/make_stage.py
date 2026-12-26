"""make_stage.py SY.stage OUT: fourteen parties of route blood at +21 from the parties of i1903sy's stage file (its members, gear and cooldowns): five one gather before
The Hoardmonger, five before Sentinel of Winter, four before Nalorakk. Spirit of Hunger 11000593 stands where the first five are placed and is dead."""
import re, sys
P = {}
for b in re.split(r'\n\n(?=\S)', open(sys.argv[1]).read()):
    if (m := re.search(r'sy([a-l])\b', b)): P[m.group(1)] = P.get(m.group(1), '') + b.strip('\n') + '\n\n'
out = ['# Fourteen parties of route blood at +21, one gather before a boss: see readers/make_stage.py.', '']
for letter, src in zip('abcdefghijklmn', 'aaaaadddddjjjj'):
    b = re.sub(rf'sy{src}\b', 'tf' + letter, P[src])
    if src == 'a': b = re.sub(r'(?m)^(  pulls_done 7)$', r'\1\n  dead 11000593', b)
    out += [b.strip('\n'), '']
open(sys.argv[2], 'w').write('\n'.join(out) + '\n')

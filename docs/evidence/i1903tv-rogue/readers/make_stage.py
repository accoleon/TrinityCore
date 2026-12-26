"""make_stage.py RIDGE.stage HOARD.stage OUT: fourteen parties of route blood at +21 under new names: the first seven of the ridge stage (from the pulls before the ridge)
and seven copies, dealt in order, of the parties of the other stage that stand one gather before The Hoardmonger."""
import re, sys
def parties(path, suffix):
    P, text = {}, open(path).read()
    for b in re.split(r'\n\n(?=\S)', text):
        if (m := re.search(suffix + r'([a-n])\b', b)): P[m.group(1)] = P.get(m.group(1), '') + b.strip('\n') + '\n\n'
    return P
ridge, hoard = parties(sys.argv[1], 'rtk'), {k: v for k, v in parties(sys.argv[2], 'tf').items() if 'dead 11000593' in v}
out = ['# Fourteen parties of route blood at +21: seven from the pulls before the ridge, seven one gather before The Hoardmonger. See readers/make_stage.py.', '']
for c in 'abcdefg': out += [re.sub(rf'rtk{c}\b', 'rtv' + c, ridge[c]).strip('\n'), '']
for c, src in zip('abcdefg', (sorted(hoard) * 2)): out += [re.sub(rf'tf{src}\b', 'wv' + c, hoard[src]).strip('\n'), '']
open(sys.argv[3], 'w').write('\n'.join(out) + '\n')

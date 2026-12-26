"""make_stage.py WJ TV TU OUT: 28 parties of i1903wj's route blood party at +21: 14 before The Hoardmonger (start of i1903tv-rogue: pulls 1-7 dead)
and 14 before Sentinel of Winter (start of i1903tu-sentinel: pulls 1-28 dead)."""
import re, sys
wj, tv, tu = (open(p).read() for p in sys.argv[1:4])
body = re.sub(r'(?m)^#.*\n', '', wj); body = body[body.index('bot '):]
one = body[:re.search(r'^party .*\n(?:  .*\n)+', body, re.M).end()]
bots = one[:one.index('party ')]
who = {'DeathKnight': 'Tarvok', 'Paladin': 'Selmira', 'Warrior': 'Dorgan', 'Shaman': 'Pelvuna', 'Rogue': 'Nivaro'}
def start(text, done):
    cls = dict(re.findall(r'(?m)^bot (\w+) \w+ \w+ (\w+)', text))
    for m in re.finditer(r'(?m)^party .*\n((?:  .*\n)+)', text):
        if re.search(rf'pulls_done {done}\b', m[1]) and 'route blood' in m[1]:
            return re.sub(r'(?m)^  cooldown (\w+)', lambda c: '  cooldown ' + who[cls[c[1]]] + 'ja', m[1])
out = []
import os
H, S = os.environ.get('PARTS', 'hs')   # the letters of the two starts: a second wave takes new members
for part, src, done in ((H, tv, 7), (S, tu, 28)):
    lines = start(src, done)
    for x in 'abcdefghijklmn':
        out.append(re.sub(r'\b(Tarvok|Selmira|Dorgan|Pelvuna|Nivaro)ja\b', lambda m: m[1] + part + x, bots + 'party ' + ','.join(n + 'ja' for n in who.values()) + '\n' + lines))
open(sys.argv[4], 'w').write(f'# 14 parties before The Hoardmonger ({H}a-{H}n), 14 before Sentinel of Winter ({S}a-{S}n), route blood at +21: readers/make_stage.py.\n\n' + '\n'.join(out))

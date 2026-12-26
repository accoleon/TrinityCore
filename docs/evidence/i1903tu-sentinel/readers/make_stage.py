"""make_stage.py TF.stage TG.stage OUT: fourteen parties from two stage files: five of route blood at +21 (tf f to j) and five of route log-24460440 at +20 (tg f to j) one gather
before Sentinel of Winter, four of blood before Nalorakk (tf k to n). Members, gear and cooldowns are theirs, the names new."""
import re, sys
def blocks(path):
    B, cur, party = [], [], False
    for l in open(path).read().split('\n'):
        if l.startswith('bot ') and not cur: cur = [l]; continue
        if cur: cur.append(l)
        if l.startswith('party '): party = True
        if party and not l.strip(): B.append('\n'.join(cur).strip('\n')); cur, party = [], False
    return B
def pick(path, old, letters): return [next(b for b in blocks(path) if re.search(rf'^bot \w+{old}{c} ', b, re.M)) for c in letters]
out = ['# Fourteen parties one gather before a boss: see readers/make_stage.py.', '']; n = iter('abcdefghijklmn')
for path, old, letters in ((sys.argv[1], 'tf', 'fghij'), (sys.argv[2], 't', 'fghij'), (sys.argv[1], 'tf', 'klmn')):
    for b, c in zip(pick(path, old, letters), letters):
        new = next(n)
        for name in re.findall(r'^bot (\w+)', b, re.M): b = re.sub(rf'\b{name}\b', name[:-len(old) - 1] + 'u' + new, b)
        out += [b, '']
open(sys.argv[3], 'w').write('\n'.join(out) + '\n')

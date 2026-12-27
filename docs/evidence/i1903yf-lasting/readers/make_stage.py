"""make_stage.py OUT STAGE:TAG...: the first fourteen parties of each STAGE, renamed to TAG and a letter. wave1.stage: round1.stage of i1903vh-echo (before
Nalorakk, w) and wave.stage of i1903xk-kicks (log-22980036 before the stairs' pulls with Stormbound Mystics, z). wave2.stage: both rounds of i1903vh-echo (u, t)."""
import re, sys
def blocks(path):
    s = re.sub(r'(?m)^#.*\n', '', open(path).read())
    bots = [b for b in re.split(r'(?m)^(?=bot |party )', s) if b.strip()]
    own = {re.match(r'bot (\S+)', b)[1]: b for b in bots if b.startswith('bot ')}
    return [([own[n] for n in re.match(r'party (\S+)', b)[1].split(',')], b) for b in bots if b.startswith('party ')]
heads, tails = ['# readers/make_stage.py', ''], []
for path, tag in (a.rsplit(':', 1) for a in sys.argv[2:]):
    for i, (own, party) in enumerate(blocks(path)[:14]):
        for n in re.match(r'party (\S+)', party)[1].split(','):
            new = n[:-2] + tag + 'abcdefghijklmn'[i]
            own = [re.sub(rf'\b{n}\b', new, b) for b in own]; party = re.sub(rf'\b{n}\b', new, party)
        heads += [b.rstrip('\n') + '\n' for b in own]; tails.append(party.rstrip('\n') + '\n')
text = '\n'.join(heads + tails); open(sys.argv[1], 'w').write(text)
b = re.findall(r'(?m)^bot (\w+)', text)
print(len(tails), 'parties', len(b), 'bots', len(set(b)), 'names', sorted(set(re.findall(r'keystone_route \S+|pulls_done \d+', text))))

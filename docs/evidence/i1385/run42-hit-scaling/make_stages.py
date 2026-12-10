"""Builds run 42's stage files from run 41's wing1-tier.stage: the raid roster under a fresh suffix, and a dummy stage
with the seven damage specs the per-hit trace compares (Arcane, Frost, Affliction, Arms, Beast Mastery, Elemental,
Retribution) at the lone Raider's Training Dummy (spawn 850249), same gear and talents.
usage: python3 -I make_stages.py <wing1-tier.stage> <out dir> <raid suffix> <dummy suffix>"""
import re, sys
src, out, rs, ds = sys.argv[1:5]
text = open(src).read()
def rename(s, suf):
    return re.sub(r'\b([A-Z][a-z]+)tr\b', r'\1' + suf, s)
body = [l for l in text.splitlines() if not l.startswith('#')]
raid = ['# Run 42: run 41 wing1-tier.stage roster under the suffix ' + rs + ' (fresh names, same gear and talents).'] + [rename(l, rs) for l in body]
open(f'{out}/wing1-hit.stage', 'w').write('\n'.join(raid) + '\n')
blocks, cur = {}, None
for l in body:
    if l.startswith('bot '):
        cur = l.split()[1][:-2]; blocks[cur] = [l]
    elif cur and l.strip():
        blocks[cur].append(l)
DUMMY = ['Wgmage', 'Keelor', 'Yves', 'Wgwarr', 'Kevyn', 'Argyll', 'Gunnar']
d = ['# Run 42: the seven damage specs of the per-hit trace at the lone Raider\'s Training Dummy (spawn 850249), wing1-tier.stage gear and talents.',
     'defaults', '  level 90', '  goal none']
for n in DUMMY:
    d += [''] + [rename(l, ds) for l in blocks[n]]
    d += ['  at 0 -8749 358.5 101.4', f'  .bots teleport {n}{ds} -8749 358.5 101.4 0', f'  .bots target {n}{ds} victim spawn 850249']
open(f'{out}/dummy-hit.stage', 'w').write('\n'.join(d) + '\n')

# The same seven bots again under fresh names for an after window, and once more on the Hero upgrade track: each
# Champion track bonus (12834-12846) replaced by the Hero track bonus the same steps up (12842-12854), the track the
# Warcraft Logs raid finder players of this encounter wear (bonus 12854/12856 at item level 334-341).
def hero(l):
    return re.sub(r'\b(128(3[4-9]|4[0-6]))\b', lambda m: str(int(m.group(1)) + 8), l) if '.bots give' in l else l
for tag, suf, fn in (('after', 'hf', lambda l: l), ('hero', 'hh', hero)):
    d = [f'# Run 42 {tag}: the seven damage specs of the per-hit trace at the lone Raider\'s Training Dummy (spawn 850249)'
         + (', Hero upgrade track gear.' if tag == 'hero' else ', wing1-tier.stage gear and talents.'),
         'defaults', '  level 90', '  goal none']
    for n in DUMMY:
        d += [''] + [fn(rename(l, suf)) for l in blocks[n]]
        d += ['  at 0 -8749 358.5 101.4', f'  .bots teleport {n}{suf} -8749 358.5 101.4 0', f'  .bots target {n}{suf} victim spawn 850249']
    open(f'{out}/dummy-{tag}.stage', 'w').write('\n'.join(d) + '\n')

# The raid roster on the Hero upgrade track under its own suffix: the item level test of the raid pull.
hq = ['# Run 42: run 41 wing1-tier.stage roster under the suffix hq, each Champion track bonus replaced by its Hero track step.'] \
    + [hero(rename(l, 'hq')) for l in body]
open(f'{out}/wing1-hero.stage', 'w').write('\n'.join(hq) + '\n')

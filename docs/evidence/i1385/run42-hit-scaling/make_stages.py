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

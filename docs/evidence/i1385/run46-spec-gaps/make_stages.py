"""Builds run 46's stage files from run 42's wing1-hero.stage (Hero upgrade track gear, suffix hq): the raid roster
under a fresh suffix with the Arms warrior's second trinket replaced (273796 is unique-equipped, so the copy in slot 13
never equips; slot 13 gets 274493, the Retribution bots' Hero-track trinket), and a dummy stage with Retribution,
Affliction, Devastation and Arms at the lone Raider's Training Dummy (spawn 850249) in one party, so Blessing of the
Bronze has a party member of another class to reach.
usage: python3 -I make_stages.py <wing1-hero.stage> <out dir> <raid suffix> <dummy suffix>"""
import re, sys
src, out, rs, ds = sys.argv[1:5]
text = open(src).read()
def rename(s, suf):
    return re.sub(r'\b([A-Z][a-z]+)hq\b', r'\1' + suf, s)
def fix_arms(l):
    return re.sub(r'^(  \.bots give Wgwarr\w+) 273796 1 0 \S+ 13$', r'\1 274493 1 0 6652;12854 13', l)
body = [fix_arms(l) for l in text.splitlines() if not l.startswith('#')]
raid = [f'# Run 46: run 42 wing1-hero.stage roster (Hero upgrade track) under the suffix {rs}; Arms slot 13 trinket 274493.'] \
    + [rename(l, rs) for l in body]
open(f'{out}/wing1-hero.stage', 'w').write('\n'.join(raid) + '\n')
blocks, cur = {}, None
for l in body:
    if l.startswith('bot '):
        cur = l.split()[1][:-2]; blocks[cur] = [l]
    elif l.startswith(('raid', 'party')):
        cur = None
    elif cur and l.strip():
        blocks[cur].append(l)
DUMMY = ['Kozal', 'Gunnar', 'Yves', 'Wgwarr']
d = ['# Run 46: Retribution, Affliction, Devastation and Arms at the lone Raider\'s Training Dummy (spawn 850249), Hero upgrade track gear, one party.',
     'defaults', '  level 90', '  goal none']
for n in DUMMY:
    d += [''] + [rename(l, ds) for l in blocks[n]]
    d += ['  at 0 -8749 358.5 101.4', f'  .bots teleport {n}{ds} -8749 358.5 101.4 0']
d += ['', 'party ' + ','.join(n + ds for n in DUMMY)]
open(f'{out}/dummy.stage', 'w').write('\n'.join(d) + '\n')

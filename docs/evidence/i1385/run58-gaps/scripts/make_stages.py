"""Builds the raid roster and the dummy stage from run 57's wing1-kz.stage (run 51 wing1-vb roster on the Hero track).
Fury's weapons follow the Warcraft Logs Nek'zali raid finder Fury players (Titan's Grip, two two-handers): 268213 and
280799 on the Hero track at item level 334 (bonus 6652/13334/12854), the pair several of those players wear; they replace
the roster's crafted one-hander 237839 and shield 237831.
usage: python3 -I make_stages.py <wing1-kz.stage> <out dir> <raid suffix>[,<raid suffix>...] <dummy suffix>"""
import re, sys
src, out, rsufs, ds = sys.argv[1:5]
body = [l for l in open(src).read().splitlines() if not l.startswith('#')]
FURY_MH = '268213 1 0 6652;13334;12854 15'
FURY_OH = '280799 1 0 6652;13334;12854 16'
def fix(l):
    m = re.match(r'(\s+\.bots give Hrwarr\w+) (237839|237831) .* (15|16)$', l)
    if m:
        return m.group(1) + ' ' + (FURY_MH if m.group(3) == '15' else FURY_OH)
    return l
def rename(l, suf):
    return re.sub(r'\b([A-Z][a-z]+)kz\b', r'\1' + suf, l)
for rs in rsufs.split(','):
    lines = ['# Raid pull: run 57 wing1-kz.stage roster (Hero track) under the suffix ' + rs + ', Fury on two two-handers as the',
             '# Warcraft Logs Nek\'zali raid finder Fury players (scripts/make_stages.py).'] + [fix(rename(l, rs)) for l in body]
    open(f'{out}/wing1-{rs}.stage', 'w').write('\n'.join(lines) + '\n')
    names = [l.split()[1:] for l in lines if l.startswith('bot ')]
    rel = ['# Releases the ' + rs + ' roster from the raid finder (goal none); staged after a restart, before the next roster.',
           'defaults', '  level 90', '  goal none'] + sum([['', 'bot ' + ' '.join(n)] for n in names], [])
    open(f'{out}/release-{rs}.stage', 'w').write('\n'.join(rel) + '\n')
blocks, cur = {}, None
for l in body:
    if l.startswith('bot '):
        cur = l.split()[1][:-2]; blocks[cur] = [l]
    elif cur and l.strip():
        blocks[cur].append(l)
d = ['# Dummy windows: the roster\'s Fury (Hero track, two two-handers), Windwalker and Elemental, three of each.',
     'defaults', '  level 90', '  goal none']
SPOT = {'Hrwarr': ('-8747 358.6 101.4', 850249), 'Argyll': ('-8744 358.0 101.4', 850249), 'Anders': ('-8746.2 335.5 101.4', 850244)}
for n, (pos, spawn) in SPOT.items():
    for k in 'abc':
        suf = ds + k
        d += [''] + [fix(rename(l, suf)) for l in blocks[n]]
        d += [f'  at 0 {pos}', f'  .bots teleport {n}{suf} {pos} 0', f'  .bots target {n}{suf} victim spawn {spawn}']
open(f'{out}/dummy.stage', 'w').write('\n'.join(d) + '\n')

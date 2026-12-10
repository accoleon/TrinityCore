"""Builds wing1-tier.stage from run 35's wing1-bf.stage (fresh suffix, the Outlaw tier set, the right spec's weapons,
no repeated or failing lines) and the dummy stage files for the 12.1 class set specs.
usage: python3 -I make_stages.py <wing1-bf.stage> <out dir>"""
import re, sys

src, out = sys.argv[1], sys.argv[2]
lines = open(src).read().splitlines()

# slot -> replacement line(s) per bot; None drops the slot's lines.
FIX = {
    'Maddox': {  # Outlaw: Chosen Bloodslayer's Hexweave (set 2064) at the other bots' tier bonus ids; a main hand.
        0: '271510 1 0 6652;12846;13692;13696;13698', 2: '271508 1 0 6652;12846;13694;13697',
        4: '271513 1 0 6652;12846;13690;13698', 6: '271509 1 0 6652;12846;13693;13698',
        9: '271511 1 0 6652;12846;13691;13697', 15: '268209 1 0 6652;12846;13333'},
    'Anders': {  # Windwalker: an agility polearm, an agility trinket for the intellect one.
        15: '268215 1 0 6652;12846;13333;13846', 16: None, 12: '270164 1 0 6652;12846;13333'},
    'Agdem': {  # Restoration shaman: an intellect mace and shield.
        15: '272270 1 0 6652;12846', 16: '237831 1 0 8793;8960;12214;12497;13667;13751;13836;14001'},
    'Fanley': {  # Holy paladin: an intellect sword and shield, an intellect trinket.
        15: '237843 1 0 8793;8960;12214;12497;12693;13667;13751;13836;14001',
        16: '237831 1 0 8793;8960;12214;12497;13667;13751;13836;14001', 13: '274495 1 0 6652;12846'},
    'Jayson': {16: None}, 'Wghunt': {16: None}, 'Korban': {16: None},
}
SUFFIX_OLD, SUFFIX_NEW = 'bf', 'tr'

def rename(s):
    return re.sub(r'\b([A-Z][a-z]+)' + SUFFIX_OLD + r'\b', r'\1' + SUFFIX_NEW, s)

bots, order, head = {}, [], []
cur = None
for l in lines:
    if l.startswith('bot '):
        cur = l.split()[1][:-2]; order.append(cur); bots[cur] = {'head': [rename(l)], 'give': {}, 'other': []}
        continue
    if cur is None:
        if not l.startswith('#'):
            head.append(l)
        continue
    if '.bots logout' in l:
        continue
    m = re.match(r'\s+\.bots give \S+ (\d+ 1 0 \S+) (\d+)$', l)
    if m:
        bots[cur]['give'].setdefault(int(m.group(2)), m.group(1))
    elif l.strip():
        bots[cur]['other'].append(rename(l))

for name, fix in FIX.items():
    for slot, rep in fix.items():
        if rep is None:
            bots[name]['give'].pop(slot, None)
        else:
            bots[name]['give'][slot] = rep

def bot_block(name, suffix):
    b = bots[name]
    out_l = [re.sub(r'^bot \S+', f'bot {name}{suffix}', b['head'][0])]
    out_l += [o for o in b['other']]
    out_l += [f'  .bots give {name}{suffix} {g} {s}' for s, g in sorted(b['give'].items())]
    return out_l

w = ['# Run 41: run 35 wing 1 roster (wing1-bf.stage) under the suffix tr: the Outlaw rogue wears Chosen Bloodslayer\'s',
     '# Hexweave (set 2064); Windwalker, Restoration shaman and Holy paladin carry their own spec\'s weapons and trinkets;',
     '# no off-hand line beside a two-hander; one line per slot.']
w += head
for n in order:
    w += [''] + bot_block(n, SUFFIX_NEW)
open(f'{out}/wing1-tier.stage', 'w').write('\n'.join(w).replace('\n\n\n', '\n\n') + '\n')

DUMMY = ['Yves', 'Sarsam', 'Kevyn', 'Gregory', 'Wghunt', 'Anders', 'Jayson', 'Elrond', 'Korban', 'Maddox']
for tag, suffix in (('before', 'tb'), ('after', 'ta')):
    d = [f'# Run 41 {tag}: one bot of each 12.1 class set spec at the lone Raider\'s Training Dummy (spawn 850249), the',
         '# wing1-tier.stage gear and talents.', 'defaults', '  level 90', '  goal none']
    for n in DUMMY:
        d += [''] + bot_block(n, suffix)
        d += [f'  at 0 -8749 358.5 101.4', f'  .bots teleport {n}{suffix} -8749 358.5 101.4 0',
              f'  .bots target {n}{suffix} victim spawn 850249']
    open(f'{out}/dummy-{tag}.stage', 'w').write('\n'.join(d) + '\n')

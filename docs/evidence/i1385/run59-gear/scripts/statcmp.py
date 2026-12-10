"""Bot secondary ratings (.bots stats lines) against the Warcraft Logs median of the spec and the chosen player.
usage: python3 -I statcmp.py [--base] <bots-stats-raw.txt> <wcl-stats.json> <stage>... (stage headers give each bot's class/spec)"""
import json, re, sys
BASE = '--base' in sys.argv
if BASE: sys.argv.remove('--base')
raw, W = open(sys.argv[1]).read(), json.load(open(sys.argv[2]))
spec_of = {}
for st in sys.argv[3:]:
    for l in open(st):
        if l.startswith('bot '):
            w = l.split('#')[0].split(); spec_of[w[1]] = (w[-2], w[-1])
CANON = {'deathknight': 'DeathKnight', 'demonhunter': 'DemonHunter', 'beastmastery': 'BeastMastery'}
def key(c, s): return CANON.get(c, c.capitalize()) + '-' + CANON.get(s, s.capitalize())
print('%-12s %-24s %5s | %-23s | %-23s | %-23s | %-23s | max dev' % ('bot', 'spec', 'ilvl', 'crit bot/med', 'haste bot/med', 'mastery bot/med', 'vers bot/med'))
for m in re.finditer(r'== (\w+)\n\S+ level 90 spec \d+ ilvl ([\d.]+).*\n\s+rating crit (\d+) .*? haste (\d+) .*? mastery (\d+) .*? vers (\d+)', raw):
    n, il, c, h, ma, v = m.group(1), float(m.group(2)), *map(int, m.groups()[2:])
    if BASE:  # subtract the rating auras (procs such as Venomcursed) the reading carried: gear stats only
        blk = raw[m.start():].split('\n== ')[0]
        for mask, amt in re.findall(r"type 189 misc (\d+) amount (-?\d+)", blk):
            mask, amt = int(mask), int(amt)
            if mask & 0x700: c -= amt
            if mask & 0xE0000: h -= amt
            if mask & 0x2000000: ma -= amt
            if mask & 0x70000000: v -= amt
    k = key(*spec_of[n]); med = W[k]['median']
    cells, devs = [], []
    for name, val in (('Crit', c), ('Haste', h), ('Mastery', ma), ('Versatility', v)):
        d = (val - med[name]) / med[name]; cells.append('%5d/%5d %+5.0f%%' % (val, med[name], 100 * d))
        if med[name] >= 300: devs.append(abs(d))
    print('%-12s %-24s %5.1f | %s | %3.0f%%' % (n, k, il, ' | '.join(cells), 100 * max(devs)))

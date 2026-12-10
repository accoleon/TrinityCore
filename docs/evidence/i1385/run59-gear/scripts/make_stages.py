"""Run 59 roster: run 58's wing1-mp.stage bots (names, races, classes, specs) with each bot's gear replaced by the
whole loadout (item ids, bonus ids, enchants, gems) of the Warcraft Logs Nek'zali raid finder player of its spec whose
secondary ratings sit nearest that spec's median in the item level band 325-331 (wcl-stats.json, wclstats.py).
usage: python3 -I make_stages.py <run58 wing1-mp.stage> <wcl-stats.json> <out dir> <kind> <suffix>[,<suffix>...]
kind: raid (goal raiding, wing1-<s>.stage + release-<s>.stage), old (run 58 gear, goal none, stats-old-<s>.stage),
      new (new gear, goal none, stats-new-<s>.stage), dummy (Fury, Windwalker, Elemental x3 at the Stormwind dummies)"""
import json, re, sys
src, stats, out, kind, sufs = sys.argv[1:6]
W = json.load(open(stats))
KEY = {('warrior', 'fury'): 'Warrior-Fury', ('warrior', 'arms'): 'Warrior-Arms', ('warrior', 'protection'): 'Warrior-Protection',
       ('paladin', 'holy'): 'Paladin-Holy', ('paladin', 'retribution'): 'Paladin-Retribution',
       ('hunter', 'beastmastery'): 'Hunter-BeastMastery', ('hunter', 'marksmanship'): 'Hunter-Marksmanship',
       ('hunter', 'survival'): 'Hunter-Survival', ('rogue', 'outlaw'): 'Rogue-Outlaw', ('priest', 'discipline'): 'Priest-Discipline',
       ('deathknight', 'unholy'): 'DeathKnight-Unholy', ('shaman', 'elemental'): 'Shaman-Elemental',
       ('shaman', 'restoration'): 'Shaman-Restoration', ('mage', 'arcane'): 'Mage-Arcane', ('mage', 'frost'): 'Mage-Frost',
       ('warlock', 'affliction'): 'Warlock-Affliction', ('monk', 'mistweaver'): 'Monk-Mistweaver',
       ('monk', 'windwalker'): 'Monk-Windwalker', ('druid', 'balance'): 'Druid-Balance',
       ('demonhunter', 'vengeance'): 'DemonHunter-Vengeance', ('evoker', 'devastation'): 'Evoker-Devastation',
       ('evoker', 'preservation'): 'Evoker-Preservation'}
bots, cur = [], None
for l in open(src).read().splitlines():
    if l.startswith('bot '):
        cur = {'head': l, 'body': []}; bots.append(cur)
    elif cur is not None and l.strip() and not l.lstrip().startswith('#'):
        cur['body'].append(l)
def base(name): return name[:-2]
def block(b, suf, new):
    w = b['head'].split(); name = base(w[1]) + suf
    head = ' '.join(['bot', name] + w[2:]); cls, spec = w[-2], w[-1]
    lines = [head, '  spec ' + spec]
    if new:
        n = W[KEY[(cls, spec)]]['nearest']
        lines[0] += '  # gear: %s fight %d, item level %d' % (n['report'], n['fight'], n['Item Level'])
        lines += ['  gear'] + ['    ' + g for g in n['gear']]
    else:
        old = b['body'][1:]
        lines += [re.sub(r'\b([A-Z][a-z]+)mp\b', lambda m: m.group(1) + suf, l) for l in old]
    return name, lines
for suf in sufs.split(','):
    if kind == 'dummy':
        SPOT = {'Hrwarr': ('-8747 358.6 101.4', 850249), 'Argyll': ('-8744 358.0 101.4', 850249), 'Anders': ('-8746.2 335.5 101.4', 850244)}
        d = ['# Dummy windows: the run 59 gear on the roster\'s Fury, Elemental and Windwalker, three of each.',
             'defaults', '  level 90', '  goal none']
        for b in bots:
            n = base(b['head'].split()[1])
            if n not in SPOT: continue
            pos, spawn = SPOT[n]
            for k in 'abc':
                name, lines = block(b, suf + k, True)
                d += [''] + lines + ['  at 0 ' + pos, '  .bots teleport %s %s 0' % (name, pos), '  .bots target %s victim spawn %d' % (name, spawn)]
        open('%s/dummy-%s.stage' % (out, suf), 'w').write('\n'.join(d) + '\n'); continue
    new = kind in ('raid', 'new')
    goal = 'raiding  # intended: the raid finder forms the raid (Bot.Raid.Enabled, Bot.Raid.DungeonId 3316), no party block' if kind == 'raid' else 'none'
    hdr = {'raid': '# Raid pull: run 58 roster under the suffix %s, each bot in the gear of the Nek\'zali raid finder player of its spec nearest the spec\'s median secondary ratings (scripts/make_stages.py).',
           'old': '# Stats read: the run 58 roster gear under the suffix %s, goal none.',
           'new': '# Stats read: the run 59 roster gear under the suffix %s, goal none.'}[kind] % suf
    d = [hdr, '', 'defaults', '  level 90', '  goal ' + goal]
    names = []
    for b in bots:
        name, lines = block(b, suf, new); names.append(b['head'].split()[2:] and [name] + b['head'].split()[2:])
        d += [''] + lines
    fn = {'raid': 'wing1-%s.stage', 'old': 'stats-old-%s.stage', 'new': 'stats-new-%s.stage'}[kind] % suf
    open('%s/%s' % (out, fn), 'w').write('\n'.join(d) + '\n')
    rel = ['# Releases the %s roster (goal none); staged after a restart, before the next roster.' % suf, 'defaults', '  level 90', '  goal none']
    rel += sum([['', 'bot ' + ' '.join(n)] for n in names], [])
    open('%s/release-%s.stage' % (out, suf), 'w').write('\n'.join(rel) + '\n')

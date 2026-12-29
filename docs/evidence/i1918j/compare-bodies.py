#!/usr/bin/env python3
"""Each moved function's body before and after the move, whitespace dropped and class qualifiers removed.

usage: compare-bodies.py TREE BASE_REV"""
import difflib, re, subprocess, sys

TREE, BASE = sys.argv[1], sys.argv[2]
B = 'src/server/game/Bots/'
OLD = ['BotDungeonMgr.cpp', 'BotDungeonMgrData.cpp', 'BotDungeonMgrHold.cpp', 'BotDungeonMgrTankSpot.cpp']
MOVED = {'BotPullerOrders.cpp': 'UpdatePack SetGatherMax SetCarry PartyFightingPack NearestAlivePackMember NoteAdds HoldAnchor Announce FollowNextTarget OpenOn'.split(),
         'BotPullerOrdersRoute.cpp': 'LoadRoutes LoadCorridors CorridorOf RouteOf RoutePullSpawnsOfBoss'.split(),
         'BotTankOrdersSpot.cpp': 'TankHoldsSpot TankHoldsSpotLocked MeleePointsRefused PickSightPoint TankSightPull SightPullSpot PickHoldSpot TankMoveAllowed'.split(),
         'BotDungeonMgr.cpp': ['LogEntryPocket']}
# file-local code that moved with them: (first line's pattern, new file)
LOCAL = [('    bool CasterStop', 'BotTankOrdersSpot.cpp'), ('    bool SightInTeleportTrigger', 'BotTankOrdersSpot.cpp')]
# functions that are file-local after the move: (name, new file)
PLAIN = [('TankHoldsSpotLocked', 'BotTankOrdersSpot.cpp'), ('MeleePointsRefused', 'BotTankOrdersSpot.cpp'),
         ('PickSightPoint', 'BotTankOrdersSpot.cpp'), ('TankSightPull', 'BotTankOrdersSpot.cpp'), ('CountFightableAttackers', 'BotGroupStuckMgr.cpp')]

def old(path):
    return subprocess.check_output(['git', '-C', TREE, 'show', f'{BASE}:{B}{path}'], text=True)

def new(path):
    return open(f'{TREE}/{B}{path}').read()

def member(text, name):
    lines = text.split('\n')
    hits = [i for i, l in enumerate(lines) if re.match(r'^\S.*\bBot\w+::%s\(' % name, l)]
    if len(hits) != 1:
        return None
    end = hits[0]
    while lines[end] != '}':
        end += 1
    return lines[hits[0]:end + 1]

def local(text, start):
    lines = text.split('\n')
    hits = [i for i, l in enumerate(lines) if l.startswith(start)]
    if not hits:
        return None
    indent = len(start) - len(start.lstrip())
    end = hits[0]
    while not (lines[end].rstrip() in (' ' * indent + '}', ' ' * indent + '};') or (end == hits[0] and lines[end].rstrip().endswith('}'))):
        end += 1
    return lines[hits[0]:end + 1]

def norm(lines):
    text = '\n'.join(lines)
    text = re.sub(r'\b(BotPullerOrders|BotTankOrders|BotDungeonMgr)::|\bsBotDungeonMgr->', '', text)
    text = re.sub(r'\)\s*const\s*\{', ') {', text, count=1)
    return re.sub(r'\s+', '', text)

olds = [old(f) for f in OLD]
equal, differ = [], []
items = [(n, f, lambda t, n=n: member(t, n)) for f, names in MOVED.items() for n in names]
def plain(text, name):
    lines = text.split('\n')
    hits = [i for i, l in enumerate(lines) if re.match(r'^ *[A-Za-z].*\b%s\(.*[^;]$' % name, l) and not l.lstrip().startswith(('return', 'if', '//'))]
    hits = [i for i in hits if '{' in [x.strip() for x in lines[i:i + 3]]]
    if len(hits) != 1:
        return None
    indent = len(lines[hits[0]]) - len(lines[hits[0]].lstrip())
    end = hits[0]
    while lines[end] != ' ' * indent + '}':
        end += 1
    return lines[hits[0]:end + 1]

names = {n for n, _ in PLAIN}
items = [i for i in items if i[0] not in names]
items += [(n, f, lambda t, n=n: member(t, n) or plain(t, n)) for n, f in PLAIN]
items += [(s.strip(), f, lambda t, s=s: local(t, s)) for s, f in LOCAL]
for name, dest, get in items:
    before = next((b for b in map(get, olds) if b), None)
    after = get(new(dest))
    assert before and after, (name, bool(before), bool(after))
    if norm(before) == norm(after):
        equal.append(name)
    else:
        differ.append((name, before, after))
print(f'equal: {len(equal)} of {len(items)}')
for name, before, after in differ:
    print(f'\n== {name}')
    for line in difflib.unified_diff([l.strip() for l in before], [l.strip() for l in after], lineterm='', n=0):
        if not line.startswith(('---', '+++')):
            print(line)

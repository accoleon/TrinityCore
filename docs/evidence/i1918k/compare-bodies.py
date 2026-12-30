#!/usr/bin/env python3
"""Each moved definition before and after the move (class qualifiers and whitespace dropped), then every other changed
line of the C++ with the qualifiers dropped.

usage: compare-bodies.py TREE BASE_REV"""
import collections, difflib, re, subprocess, sys

TREE, BASE = sys.argv[1], sys.argv[2]
B = 'src/server/game/Bots/'
OLD = ['BotDungeonMgr.cpp', 'BotDungeonMgrData.cpp', 'BotDungeonMgrGuideWalk.cpp']
WALK, ROUTE, DONE = 'BotGuideWalkOrders.cpp', 'BotGuideWalkOrdersRoute.cpp', 'BotCompletionOrders.cpp'
MOVED = {
    WALK: '''BuildMapSpawnIndex ResolveGuide SeedGuideFromBosses SetStagedGuideStart ApplyStagedGuideStart CurrentGuideStep
        GuideLinkedEncounter GuideOrderEncounterLocked GuideStepDone AdvanceGuide ReturnToGuideOrder LogSkippedGuideRow
        GuideStepInsideInstance LogOutOfInstanceGuideRow GuideStepZ GuideWalkTarget GuidePathRow AdvanceGuidePath
        WaypointWalkClearTrash GuideStepAhead SpawnAnchoredStep WalkToGuideStep GuideChat AnnounceGuideStep KeepGuideClocks
        NextBossOf OpenGuideStep FinishLinkedGuideSteps'''.split(),
    ROUTE: 'RouteFallbackEnabled RouteRowOutsideWing RouteRowDone AdvanceRoute'.split(),
    DONE: '''IsRunFinished EnterEnding UpdateEnding ScanKillBook CreditKillBook LootKillBook FullClear UpdateCompletion
        EmitRunLeave EndedReason WriteRunEnd LoadEventSummoned'''.split()}
# file-local code: (first line's pattern, new file)
LOCAL = [('    bool IsActionableGuideStep', WALK), ('    char const* GuideRoleTag', WALK), ('    Player* PickGuideSpeaker', WALK),
         ('    char const* GuideTipMechanism', WALK), ('    std::vector<BotMapSpawnPoint> const& GetMapSpawnPoints', WALK),
         ('    struct BotMapSpawnPoint', 'BotGuideWalkOrdersInternal.h'), ('    bool IsUnfinishedEncounterBoss', ROUTE),
         ('    bool GroupHasRealPlayer', 'BotDungeonMgrInternal.cpp')]
# members that are file-local after the move: (name, new file)
PLAIN = [('EventSummoned', DONE), ('EventSummonedText', DONE)]

def show(rev, path):
    return subprocess.check_output(['git', '-C', TREE, 'show', f'{rev}:{path}'], text=True, stderr=subprocess.DEVNULL)

def old(path):
    return show(BASE, B + path)

def new(path):
    return open(f'{TREE}/{B}{path}').read()

def block(lines, start):
    indent = len(lines[start]) - len(lines[start].lstrip())
    if lines[start].rstrip().endswith('}'):
        return lines[start:start + 1]
    end = start
    while lines[end].rstrip() not in (' ' * indent + '}', ' ' * indent + '};'):
        end += 1
    return lines[start:end + 1]

def member(text, name):
    lines = text.split('\n')
    hits = [i for i, l in enumerate(lines) if re.match(r'^[A-Za-z].*\bBot\w+::%s\(' % name, l)]
    return block(lines, hits[0]) if len(hits) == 1 else None

def plain(text, name):
    lines = text.split('\n')
    hits = [i for i, l in enumerate(lines) if re.match(r'^ *[A-Za-z].*\b%s\(.*[^;]$' % name, l)
            and not l.lstrip().startswith(('return', 'if')) and '{' in [x.strip() for x in lines[i:i + 3]]]
    return block(lines, hits[0]) if len(hits) == 1 else None

def local(text, start):
    lines = text.split('\n')
    hits = [i for i, l in enumerate(lines) if l.startswith(start) and not l.rstrip().endswith(';')]
    return block(lines, hits[0]) if hits else None

QUAL = r'\b(BotGuideWalkOrders|BotCompletionOrders|BotDungeonMgr)::|\bsBotDungeonMgr->'

def norm(lines):
    text = re.sub(QUAL, '', '\n'.join(lines))
    text = re.sub(r'\)\s*const(\s*\{)', r')\1', text, count=1)
    return re.sub(r'\s+', '', text)

olds = [old(f) for f in OLD]
items = [(n, f, lambda t, n=n: member(t, n)) for f, names in MOVED.items() for n in names]
items += [(n, f, lambda t, n=n: member(t, n) or plain(t, n)) for n, f in PLAIN]
items += [(s.strip(), f, lambda t, s=s: local(t, s)) for s, f in LOCAL]
equal, differ = [], []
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

# Every code line (comments, includes and qualifiers dropped) of the old files and all other changed C++ files, against the
# new tree: what is left over on either side is not a move.
changed = subprocess.check_output(['git', '-C', TREE, 'diff', '--no-renames', '--name-only', BASE, '--', 'src'], text=True).split()

def code(text):
    out = collections.Counter()
    for l in text.split('\n'):
        l = re.sub(r'//.*', '', l).strip()
        if not l or l.startswith(('#include', '/*', '*')):
            continue
        l = re.sub(QUAL, '', l)
        out[re.sub(r'\s+', '', l)] += 1
    return out

before, after = collections.Counter(), collections.Counter()
for path in changed:
    if path.endswith('.h') and re.search(r'(BotDungeonMgr|BotGuideWalkOrders|BotCompletionOrders)\.h$', path):
        continue    # the class declarations: reviewed as headers
    try:
        before += code(show(BASE, path))
    except subprocess.CalledProcessError:
        pass
    try:
        after += code(open(f'{TREE}/{path}').read())
    except FileNotFoundError:
        pass
for label, left in (('only before', before - after), ('only after', after - before)):
    print(f'\n== code lines {label} (the three class headers left out)')
    for line, n in sorted(left.items()):
        print(f'  {n} x {line}')

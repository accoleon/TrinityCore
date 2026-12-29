"""The functions left in BotDungeonMgr*.cpp with their place, length and callers. A caller of another file is `sBotDungeonMgr->X(` or
`BotDungeonMgr::X(`; inside the BotDungeonMgr files an unqualified call counts too. usage: remaining.py <tree>"""
import glob, os, re, sys
B = sys.argv[1] + '/src/server/game/Bots/'
own = sorted(glob.glob(B + 'BotDungeonMgr*.cpp'))
rest = [f for r, _, fs in os.walk(sys.argv[1] + '/src/server') for f in (os.path.join(r, x) for x in fs) if f.endswith(('.cpp', '.h')) and f not in own
        and os.path.basename(f) not in ('BotDungeonMgr.h', 'BotDungeonMgrInternal.h')]
strip = lambda s: re.sub(r'//[^\n]*', '', s)
text = {f: strip(open(f, errors='replace').read()) for f in own + rest}
total = 0
for f in own + [B + 'BotDungeonMgr.h', B + 'BotDungeonMgrInternal.h']:
    n = open(f).read().count('\n'); total += n; print(f'{os.path.basename(f)}: {n}')
print(f'total {total}\n\n| function | file:line | lines | callers (calls) |\n|---|---|---|---|')
for f in own:
    src = open(f).read()
    for m in re.finditer(r'^[A-Za-z][^\n;=]*\bBotDungeonMgr::(~?\w+)\(', src, re.M):
        name, line = m[1], src.count('\n', 0, m.start()) + 1
        lines = src.count('\n', m.start(), src.index('\n}\n', m.start())) + 2
        calls = []
        for g, t in text.items():
            pat = r'(?:sBotDungeonMgr->|BotDungeonMgr::)' + name + r'\('
            n = len(re.findall(pat, t)) - len(re.findall(r'^[A-Za-z][^\n;=]*\bBotDungeonMgr::' + name + r'\(', t, re.M))
            if g in own: n += len(re.findall(r'(?<![\w:>.])' + name + r'\(', t))
            if n > 0: calls.append(os.path.basename(g).rsplit('.', 1)[0] + (f' {n}' if n > 1 else ''))
        place = os.path.basename(f)[:-4]; place = place.replace('BotDungeonMgr', '') or 'BotDungeonMgr'
        print(f'| `{name}` | {place}:{line} | {lines} | {", ".join(sorted(calls)) or "none"} |')

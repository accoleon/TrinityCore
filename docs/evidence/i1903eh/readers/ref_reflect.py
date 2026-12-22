"""What the reference Arms Warriors press Spell Reflection 23920 on: the enemy abilities that hit the warrior, and the magic
damage it and the party took, in the 5 s after each press (its duration), against the same measure at every second of the fight."""
import importlib.machinery, importlib.util, json, sys
from collections import defaultdict, Counter
sys.dont_write_bytecode = True
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
l = importlib.machinery.SourceFileLoader('mc', '/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare')
s = importlib.util.spec_from_loader('mc', l); mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
c = mc.WclCache(mc.runtime_root() / 'cache' / 'warcraftlogs')
for run in sys.argv[1:]:
    r = mc.resolve_ref(run, c); act, ab = r.master(); pl = r.players()
    w = [p for p, i in pl.items() if i['spec'] == 'Warrior-Arms'][0]
    dt = [e for e in r.events('DamageTaken', 'Friendlies', check=False) if e['type'] == 'damage' and act.get(e.get('sourceID'), {}).get('type') != 'Player']
    mx = max([e.get('maxHitPoints') or 0 for e in dt if e['targetID'] == w] or [0])
    per = defaultdict(float)
    mine = [(r.fs(e['timestamp']), e.get('abilityGameID'), e.get('unmitigatedAmount') or e.get('amount', 0), e.get('amount', 0) + e.get('absorbed', 0)) for e in dt if e['targetID'] == w and e.get('abilityGameID') != 1]
    casts = [(r.fs(e['timestamp']), e['abilityGameID']) for e in r.events('Casts', 'Friendlies', check=False) if e.get('sourceID') == w and e['type'] == 'cast']
    sr = [t for t, a in casts if a == 23920]
    enemy = [(r.fs(e['timestamp']), e['abilityGameID'], e['type']) for e in r.events('Casts', 'Enemies', check=False)]
    gaps = [round(b - a) for a, b in zip(sr, sr[1:])]
    lead = Counter(); tot = []
    for t in sr:
        h = Counter()
        for x, a, u, n in mine:
            if t <= x <= t + 5: h[ab.get(a)] += u
        top = h.most_common(1)
        lead[top[0][0] if top else '(nothing hit the warrior)'] += 1
        tot.append(sum(h.values()))
        near = sorted({ab.get(a) for x, a, y in enemy if t - 1.6 <= x <= t + 3 and ab.get(a) not in ('Melee', None)})
        if '-v' in sys.argv[0:1] or run == '26582959':
            print(f'{t:7.1f}', [(k, round(v / 1e3)) for k, v in h.most_common(3)], '| enemy casts', near[:6])
    print(run, 'level', r.record.get('mythic_level'), 'presses', len(sr), 'gaps', sorted(gaps)[:12], 'top ability after a press', lead.most_common(12))

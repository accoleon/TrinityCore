"""outlaw_fazed_ref.py : the +24 log's Outlaw: normal hits before mitigation over attack power, by the Fazed 441224 stacks on the victim at the hit."""
import sys, statistics as st, collections as C, importlib.util, importlib.machinery
R = '/home/accoleon/wowmidnight'
l = importlib.machinery.SourceFileLoader('mpc', R + '/tools/mplus-compare/mplus-compare'); m = importlib.util.module_from_spec(importlib.util.spec_from_loader('mpc', l)); sys.modules['mpc'] = m; l.exec_module(m)
r = m.resolve_ref('Rq8vjW6TXLaMwYPA#1', m.WclCache(m.runtime_root() / 'cache' / 'warcraftlogs'))
D = r.events('DamageDone', 'Friendlies', check=False); pl = r.players(); me = next(i for i, p in pl.items() if p['spec'] == 'Rogue-Outlaw')
print('attack power field present', sum(1 for e in D if e.get('attackPower')), 'of', len(D))
F = [e for e in r.events('Debuffs', 'Enemies', check=False) if e.get('sourceID') == me]
print('debuffs of the Outlaw', C.Counter((e['abilityGameID'], e['type']) for e in F).most_common(14))
key = lambda e: (e['targetID'], e.get('targetInstance', 0)); ev = C.defaultdict(list)
for e in F:
    if e['abilityGameID'] == 441224: ev[key(e)].append((e['timestamp'], {'applydebuff': 1, 'removedebuff': 0}.get(e['type'], e.get('stack', 1))))
def stacks(k, t):
    s = 0
    for x, n in ev.get(k, ()):
        if x >= t: break
        s = n
    return s
for sid, lo, hi, name in ((1, 2.2, 9, 'main hand swing'), (1, .3, 2.0, 'off hand swing'), (86392, 0, 99, 'Main Gauche'), (193315, 0, 99, 'Sinister Strike'), (2098, 0, 99, 'Dispatch'), (22482, 0, 99, 'Blade Flurry')):
    G = C.defaultdict(list)
    for e in D:
        if e.get('sourceID') != me or e['abilityGameID'] != sid or e.get('hitType') != 1 or not e.get('unmitigatedAmount'): continue
        x = e['unmitigatedAmount'] / (e.get('attackPower') or 4080)
        if lo < x < hi: G[stacks(key(e), e['timestamp'])].append(x)
    print(name, {k: (round(st.median(v), 3), len(v)) for k, v in sorted(G.items())})

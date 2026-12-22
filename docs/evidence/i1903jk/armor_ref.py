"""Share of a physical hit that is left after the target's armor in the reference (amount + absorbed over unmitigatedAmount), by spec, spell and creature.
Colossus Smash and Master of Warfare lower it for the warrior, so the other specs' melee swings are the clean reading."""
import sys, statistics as st, collections as C, importlib.util, importlib.machinery
R = '/home/accoleon/wowmidnight'
l = importlib.machinery.SourceFileLoader('mpc', R + '/tools/mplus-compare/mplus-compare'); m = importlib.util.module_from_spec(importlib.util.spec_from_loader('mpc', l)); sys.modules['mpc'] = m; l.exec_module(m)
r = m.resolve_ref('Rq8vjW6TXLaMwYPA#1', m.WclCache(m.runtime_root() / 'cache' / 'warcraftlogs'))
D = r.events('DamageDone', 'Friendlies', check=False); act = r.master()[0]; pl = r.players()
W = {1: 'melee', 12294: 'Mortal Strike', 7384: 'Overpower', 1464: 'Slam', 315961: 'Dreadnaught', 388539: 'Rend', 193315: 'Sinister Strike', 2098: 'Dispatch', 5221: 'Shred', 106785: 'Swipe', 100780: 'Tiger Palm', 205523: 'Blackout Kick', 22482: 'Blade Flurry'}
S = C.defaultdict(list); N = C.defaultdict(list); keys = C.Counter()
for e in D:
    keys.update(e.keys())
    p = pl.get(e.get('sourceID')); s = e.get('abilityGameID')
    if not p or s not in W or not e.get('unmitigatedAmount'): continue
    x = (e.get('amount', 0) + e.get('absorbed', 0) + e.get('overkill', 0)) / e['unmitigatedAmount']
    S[(p['spec'], W[s])].append(x)
    if s == 1 and p['spec'] != 'Warrior-Arms': N[act.get(e['targetID'], {}).get('name')].append(x)
print('event fields', dict(keys.most_common(24)))
q = lambda v: ' '.join('%.3f' % z for z in st.quantiles(v, n=10)[::2])
for k, v in sorted(S.items()):
    if len(v) > 15: print(*k, len(v), 'deciles 1 3 5 7 9:', q(v))
print('melee swings of the other four by creature')
for k, v in sorted(N.items(), key=lambda t: -len(t[1]))[:14]:
    if len(v) > 9: print('  ', k, len(v), 'median %.3f' % st.median(v))

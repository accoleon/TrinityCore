"""draws.py - the seven +24 logs: creatures a member other than the tank struck first before The Hoardmonger, with which spell, the seconds since its Tricks of the Trade and until the tank struck it; and the tank's lead over the first member on the rest"""
import collections as C, importlib.machinery, importlib.util, sys, json, glob
W = '/home/accoleon/wowmidnight/.claude/worktrees/mplus-refs-den/'; sys.path.insert(0, W + 'tools/mplus-compare')
l = importlib.machinery.SourceFileLoader('mc', W + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l); mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
import statistics as st
CACHE = mc.WclCache(mc.runtime_root() / 'cache' / 'warcraftlogs')
for f in sorted(glob.glob(W + 'docs/reference/mplus/den-of-nalorakk/*.json')):
    d = json.load(open(f))
    if d['mythic_level'] != 24: continue
    ref = mc.resolve_ref(f'{d["wcl"]["report"]}#{d["wcl"]["fight"]}', CACHE); pl = ref.players(); act, ab = ref.master(); ow = ref.owner()
    tank = {i for i, p in pl.items() if p['role'] == 'tank'}; F = {}; T = {}
    tr = [(ref.fs(e['timestamp']), e['sourceID']) for e in ref.events('Casts', 'Friendlies', check=False) if e.get('abilityGameID') in (57934, 1224098, 34477)]
    for e in ref.events('DamageDone', 'Friendlies', check=False):
        s = ref.fs(e['timestamp']); k = (e.get('targetID'), e.get('targetInstance')); o = ow.get(e['sourceID'], e['sourceID'])
        if s > 285 or not act.get(k[0], {}).get('gameID'): continue
        if o in tank: T.setdefault(k, s)
        elif o in pl: F.setdefault(k, (s, o, e['abilityGameID']))
    lead = []; rows = []
    for k, (s, o, a) in sorted(F.items(), key=lambda x: x[1][0]):
        t = T.get(k)
        if t is not None: lead.append(s - t)
        if t is None or t > s + .2: rows.append((round(s, 1), act[k[0]]['gameID'], pl[o]['spec'], a, ab.get(a), 'tank %s' % ('never' if t is None else f'+{t-s:.1f}s'), 'Tricks %.0f s before' % min([s - q for q, w in tr if w == o and q <= s], default=-1)))
    print(d['run_id'], 'creatures', len(F), 'a member first', len(rows), f'median lead of the tank {st.median(lead):.1f} s; Tricks casts {len(tr)}')
    for r in rows[:14]: print('   ', *r)

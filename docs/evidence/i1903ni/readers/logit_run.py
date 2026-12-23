"""logit_run.py: whom the healers of the cached logged runs heal over the whole run, by missing health and role, bosses apart from the rest (the fit of logit.py)."""
import os, sys, json, bisect, collections as C
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [os.path.join(HERE, '../../i1903mg/readers')]
import gaps as G; mpc = G.mpc; import numpy as np
src = open(os.path.join(HERE, 'logit.py')).read(); exec(src[src.index('def fit'):src.index('A = []')])
cache = mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs')
names = ('Flash of Light', 'Holy Light', 'Word of Glory', 'Holy Shock', 'Riptide', 'Healing Wave', 'Chain Heal', 'Unleash Life'); ALL = []; HOLY = []; BL = []
for rid in ('26968381', '26582959', '26019547', '26976463', '27177711', '27217303', '27263458', '27596246'):
    try: r = mpc.resolve_ref(rid, cache)
    except mpc.Fail:
        d = json.load(open(f'/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/{rid}.json')); r = mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}", cache)
    pl = r.players(); end = r.fs(r.end_ms) if r.end_ms else 2400; act, ab = r.master(); sp = {g: i['spec'] for g, i in pl.items()}
    tank = [g for g, s in sp.items() if 'Guardian' in s or 'Brewmaster' in s] or [g for g, s in sp.items() if s.startswith('DeathKnight')]; heal = [g for g, s in sp.items() if s.split('-')[-1] in ('Holy', 'Restoration')][0]
    hp = C.defaultdict(list)
    try: ev = r.events('Casts', 'Friendlies', 0, end); hl = r.events('Healing', 'Friendlies', 0, end, check=False)
    except Exception as x: print(rid, str(x)[:80]); continue
    ev = list(ev); hl = list(hl)
    for e in ev + hl:
        if e.get('maxHitPoints') and e.get('resourceActor') in (1, 2):
            g = e['sourceID'] if e['resourceActor'] == 1 else e.get('targetID'); hp[g].append((r.fs(e['timestamp']), 100 * e['hitPoints'] / e['maxHitPoints']))
    for v in hp.values(): v.sort()
    c = [(r.fs(e['timestamp']) - .05, e['targetID']) for e in ev if e['sourceID'] == heal and e['type'] == 'cast' and (ab.get(e['abilityGameID']) in names) and e.get('targetID') in sp]
    X = rows(c, hp, tank[0], heal, sp); print(rid, sp[heal], sp[tank[0]], len(X))
    if len(X) > 30: ALL += X; (HOLY if 'Holy' in sp[heal] else BL).extend(X); report('   ' + rid, X)
report('all runs', ALL); report('Holy with a Blood tank', HOLY); report('Restoration', BL)

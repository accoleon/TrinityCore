"""The reference 26582959's first gather: damage per second by spec and creatures struck in 3 s, 0-40 s after its stand at 31.0 s; its group cooldowns."""
import sys, pickle, collections as C, importlib.machinery, importlib.util
from pathlib import Path
ROOT = Path('/home/accoleon/wowmidnight'); sys.path.insert(0, str(ROOT / 'tools/lib'))
l = importlib.machinery.SourceFileLoader('mpc', str(ROOT / 'tools/mplus-compare/mplus-compare')); s = importlib.util.spec_from_loader('mpc', l); mpc = importlib.util.module_from_spec(s); l.exec_module(mpc)
r = mpc.resolve_ref('26582959', mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs')); act, ab = r.master(); pl = r.players(); own = r.owner(); ST = 31.0
spec = {g: i['spec'].split('-')[-1] for g, i in pl.items()}
M = {'Brewmaster':'Brew','Restoration':'Resto','Feral':'Feral','Arms':'Arms','Outlaw':'Outlaw'}
D = []
for e in mpc.ref_damage_events(r, ST - 1, ST + 41):
    g = e.get('sourceID'); g = g if g in pl else own.get(g)
    if e['type'] != 'damage' or g is None or e.get('targetID') in pl or e.get('targetID') in own: continue
    if act.get(e['targetID'], {}).get('type') == 'Player': continue
    D.append((r.fs(e['timestamp']) - ST, M[spec[g]], (e['targetID'], e.get('targetInstance') or 0), e.get('amount', 0) + e.get('absorbed', 0)))
casts = [(r.fs(e['timestamp']) - ST, M[spec[e['sourceID']]], e['abilityGameID']) for e in r.events('Casts', 'Friendlies', ST - 20, ST + 120) if e['type'] == 'cast' and e.get('sourceID') in pl]
pickle.dump((D, casts), open('ref.pkl', 'wb'))
from stats import spec_stats
print(spec_stats(D))
print([(round(t, 1), w, s) for t, w, s in casts if s in (108280, 98008, 97462, 114052)])

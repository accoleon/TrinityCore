"""The reference tank's attack power at each cast from FROM to TO s with the aura changes between (what moves it).
usage: refap.py REF FROM TO"""
import sys, collections
from importlib.machinery import SourceFileLoader
from importlib.util import spec_from_loader, module_from_spec
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
P = '/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'
spec = spec_from_loader('mpc', SourceFileLoader('mpc', P)); mpc = module_from_spec(spec); spec.loader.exec_module(mpc)
ref = mpc.resolve_ref(sys.argv[1], mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs'))
lo, hi = float(sys.argv[2]), float(sys.argv[3])
tank = [a for a, p in ref.players().items() if p['role'] == 'tank'][0]
_, ab = ref.master()
rows = []
for e in ref.events('Casts', 'Friendlies', lo, hi, check=False):
    if e.get('sourceID') == tank and e.get('attackPower'):
        rows.append((e['timestamp'], f"AP {e['attackPower']}  ({ab.get(e.get('abilityGameID'))})"))
for e in ref.events('Buffs', 'Friendlies', lo, hi, check=False):
    if e.get('targetID') == tank and e['type'] in ('applybuff', 'removebuff', 'applybuffstack', 'removebuffstack'):
        rows.append((e['timestamp'], f"   {e['type']} {ab.get(e.get('abilityGameID'))} {e.get('abilityGameID')} {e.get('stack', '')}"))
last = None
for t, s in sorted(rows):
    if s.startswith('AP'):
        v = s.split()[1]
        if v == last: continue
        last = v
    print(f"{ref.fs(t):7.1f} {s}")

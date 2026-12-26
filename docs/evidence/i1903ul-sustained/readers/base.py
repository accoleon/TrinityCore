"""Both sides as Side objects (sh.py) with their places (mplus-compare's byplace). base.py DB: builds and keeps them under $SH_TMP."""
import warnings; warnings.filterwarnings('ignore')
from sh import *
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor
bp = mc.byplace; LAY = Path('/home/accoleon/wowmidnight/tools/mplus-run/dungeons/den-of-nalorakk.toml')
MAIN = ('22980036', '26968381')
LOGS = ('22980036', '26968381', '22537757', '23320902', '23351536', '24460440', '24953478', '26019547', '26582959', '26976463', '27177711', '27217303', '27263458', '27596246', '27648502', '27681167', '27700909')
BIG = {'Warrior-Arms': {107574: 20}, 'Rogue-Subtlety': {121471: 20, 185313: 10}, 'DeathKnight-Blood': {49028: 16}, 'Shaman-Elemental': {114050: 20}, 'Paladin-Holy': {31884: 20}}  # major cooldown: seconds its burst runs
def log(r):
    f = f'{T}/ref/pl-{r}.pkl'
    if os.path.exists(f): return pickle.load(open(f, 'rb'))
    try:
        s = load_ref('log-' + r); s.name = r; s.places = bp.ref_side(str(LAY), r, mc.runtime_root() / 'cache' / 'warcraftlogs')['places']
    except BaseException as e: print(r, 'left out:', str(e)[:200]); return None
    pickle.dump(s, open(f, 'wb')); return s
def _k(a): return bp.read_key(*a)
def ours(db, route='blood'):
    st = os.stat(db); f = f'{T}/ref/pl-{os.path.basename(db)}-{st.st_size}-{route}.pkl'
    if os.path.exists(f): return pickle.load(open(f, 'rb'))
    S = load_ours(db, route)
    with ProcessPoolExecutor(8) as p: K = list(p.map(_k, [(db, s.run, s.inst, str(LAY), s.name) for s in S]))
    for s, k in zip(S, K): s.places = k['places']; s.active = k['active']
    pickle.dump(S, open(f, 'wb')); return S
def logs(spec=None): return [s for s in (log(r) for r in LOGS) if s and (spec is None or spec in {d[1] for d in s.dmg})]
if __name__ == '__main__':
    print('ours', [(s.name, len(s.dmg), len(s.casts)) for s in ours(sys.argv[1])]); print('logs', [(s.name, len(s.places)) for s in logs()])
    for s in ours(sys.argv[1])[:1] + logs()[:1]: print(s.name, {k: [round(x) for x in v] for k, v in s.places.items()})

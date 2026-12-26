"""Auras of the members as spans: {spec: {spell: [(from, to)]}}, log and ours."""
from sh import *
def spans(rows, lo, hi):
    out = []; since = None
    for i, (t, k, *_) in enumerate(rows):
        if i == 0 and k != 'on': since = lo
        if k == 'off':
            if since is not None: out.append((since, t)); since = None
        elif since is None: since = t
    if since is not None: out.append((since, hi))
    return out
def ref_au(route):
    f = f'{T}/ref/{route}-au.pkl'
    if os.path.exists(f): return pickle.load(open(f, 'rb'))
    r = ref(route); pl = r.players()
    out = {pl[a]['spec']: {s: spans(v, -30, 2000) for s, v in m.items()} for a, m in mc.ref_auras(r, -5, 2000).items()}
    pickle.dump(out, open(f, 'wb')); return out
def our_au(db, s):
    f = f'{T}/ref/{os.path.basename(db)}-{s.name}-au.pkl'
    if os.path.exists(f): return pickle.load(open(f, 'rb'))
    d = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
    P = types.SimpleNamespace(db=OursDb(d), run=s.run, members=s.mem)
    P.db.q = lambda sql, *a: d.execute(sql, a).fetchall()
    out = {mc.SPEC_NAMES.get(s.mem[g][0]): {sp: spans([(t - s.st / 1000, k) for t, k in v], -30, 2000) for sp, v in m.items()} for g, m in mc.our_auras(P, s.st + 2000000).items()}
    pickle.dump(out, open(f, 'wb')); return out
def up(sp, t): return any(a <= t <= z for a, z in sp or ())

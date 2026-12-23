"""facts.py: i1903nv's replay with what this branch adds to the projection's facts: the draw of one pack, the majors and the haste that run already as a pull is brought to a fight (from the recorded casts).
new(L, ...) and old(L, ...) project one recorded gather; `running(src, members, t)` reads the casts."""
import base as B, ctypes, json, sqlite3, collections as C
R = B.R; D = ctypes.c_double; MAJOR = {107574: 20, 121471: 20, 114050: 15}; LUST = {2825, 32182, 80353, 390386}; HEAD = 'ea07a676b97'
R.SEED[250478] = (104463, 480000, 808e3)     # the row since 2026_12_22: its damage on the members is even (scatter 0.35)
def lib(name, ref=None, sub=()):
    """replay.lib with this set's project.cpp"""
    old = R.__file__; R.__file__ = __file__
    try:
        run = R.subprocess.run
        def go(a, **k): return run([a[0], *([] if ref else ['-DRUNS']), *a[1:]], **k) if a[0] == 'g++' else run(a, **k)
        R.subprocess = type('S', (), dict(run=staticmethod(go))); L = R.lib(name, ref, sub)
    finally: R.__file__ = old; import subprocess; R.subprocess = subprocess
    L.running.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.POINTER(D), D]; L.new = not ref; return L
CASTS = {}
def casts(src):
    if src not in CASTS:
        c = sqlite3.connect(f'file:{B.W}/raw/{src}.sqlite?mode=ro', uri=True); nm = dict(c.execute('select guid,name from bot')); out = C.defaultdict(list)
        for t, g, p in c.execute("select t,guid,payload from event where run_id=3 and subsystem='Combat' and type='cast' and feature in ('cooldown','lust','rotation') order by t"):
            sp = json.loads(p).get('spell')
            if sp in MAJOR or sp in LUST: out[nm.get(g)].append((t, sp))
        for t, p in c.execute("select t,payload from event where run_id=3 and feature='controller' and type='lust_schedule'"):
            p = json.loads(p)
            if p['result'] == 'cast': out['lust', p['party']].append((t, 0))
        CASTS[src] = out
    return CASTS[src]
def running(src, d, t):
    """(dealers with a major, the seconds the running ones have left, the haste's) at \\a t"""
    K = casts(src); who = [m.split(':')[0] for m in d['members'].split() if m.split(':')[1] == 'd']; left = []
    for m in who: left += [x for x in [max([MAJOR[s] - (t - a) / 1000 for a, s in K.get(m, []) if s in MAJOR and a <= t] or [0])] if x > 0]
    g = int(d['group'].split('-')[-1], 16); lust = max([40 - (t - a) / 1000 for a, _ in K.get(('lust', g), []) if a <= t] or [0]); return len(who), left, max(0, lust)
def project(L, f, T=None, cut=True, t=None, packs=None, **over):
    T = T or R.targets(f); d = f['d']; beside = any(x[6] for x in T); src = f['src']
    if L.new:
        k, left, lust = running(src, d, t if t is not None else f['t1'] - int(f['o']['fight_s'] * 1000)) if beside else (0, [], 0); L.running(k, len(left), (D * 8)(*left), lust)
        if (packs or d['pulls_taken']) == 1:
            drawn = [x[5] for x in T if not x[6]]; fix = max(drawn) + 4 if drawn else 0; old = max; R.max = lambda *a: fix if a and a[0] == 13.0 else old(*a)
            try: return R.project(L, f, T, cut, **over)
            finally: del R.max
    return R.project(L, f, T, cut, **over)

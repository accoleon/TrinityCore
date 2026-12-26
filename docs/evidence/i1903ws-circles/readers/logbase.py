"""A stored log through mplus-compare's reader: L = Log(run); positions (x, y) in the game's yards."""
import sys, math, pathlib, collections, importlib.machinery, importlib.util
from bisect import bisect
R = '/home/accoleon/wowmidnight/'
sys.path[:0] = [R + 'tools/lib', R + 'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', R + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l)
mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
cache = mc.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'))
RUNS = '22537757 22980036 23320902 23351536 24460440 24884139 24953478 26019547 26582959 26968381 26976463 27177711 27217303 27263458 27596246 27648502 27677950 27681167 27700909'.split()
class Log:
    def __init__(self, run):
        self.r = r = mc.resolve_ref(run, cache); self.A, self.ab = r.master(); self.pl = r.players(); self.ow = r.owner()
        self.P = collections.defaultdict(list)
        for q, v in r.positions().items():
            a = int(q.split('.')[0]); self.P[a if a in self.pl else q] = sorted((x[0], x[2], -x[1]) for x in v)
    def ent(self, a): return (self.A.get(a) or {}).get('gameID') or 0
    def spec(self, g): return self.pl[g]['spec'].split('-')[-1]
    def ev(self, d, h, lo, hi): return [e for e in self.r.events(d, h, lo, hi, check=False)]
    def t(self, e): return self.r.fs(e['timestamp'])
    def at(self, g, t, tol=1.2):
        v = self.P.get(g, []); i = bisect(v, (t,))
        a, b = (v[i - 1] if i else None), (v[i] if i < len(v) else None)
        if a and b and b[0] - a[0] <= 2 * tol:
            s = (t - a[0]) / max(b[0] - a[0], .001); return a[1] + (b[1] - a[1]) * s, a[2] + (b[2] - a[2]) * s
        for p in (a, b):
            if p and abs(p[0] - t) <= tol: return p[1:]

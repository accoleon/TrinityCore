"""sizes.py: the gathers of the wave by their most creatures alive at once: how many, first deaths in them as recorded, and those left in the replay with the server's corrections (levers.py: one pool at a time, 1 s later) and the announced pool."""
import io, contextlib
from replay import *
with contextlib.redirect_stdout(io.StringIO()): import levers as L
for keys, ps in (("+24", P24), ("+20", P20)):
    T = collections.defaultdict(lambda: [0, 0, 0, 0, 0])
    for n in ps:
        k = next(k for k in L.K if k.n == n); f, a, _ = judge(k, L.base(k)); _, b, _ = judge(k, L.young(k, 1)); g, s = [], None
        for t in range(int(k.r.hoard) + 1):
            c = len(alive(k.r, t))
            if c and s is None: s, pk = t, 0
            if c: pk = max(pk, c)
            if s is not None and (not c or t == int(k.r.hoard)): g.append((s, t, pk)); s = None
        for s, e, pk in g:
            b_ = "1-6" if pk < 7 else "7-10" if pk < 11 else "11-14" if pk < 15 else "15+"; q_ = T[b_]; d = [x for x in f if s <= x[0] <= e + 6]; q_[0] += 1; q_[1] += bool(d); q_[2] += len(d); q_[3] += len([x for x in d if x not in a]); q_[4] += len([x for x in d if x not in b])
    for b_ in ("1-6", "7-10", "11-14", "15+"):
        if b_ in T: q_ = T[b_]; print(f"{keys} {b_:5s} creatures: {q_[0]:2d} gathers, {q_[1]} with a first death | first deaths {q_[2]} recorded, {q_[3]} after the server fix, {q_[4]} with the pool announced")

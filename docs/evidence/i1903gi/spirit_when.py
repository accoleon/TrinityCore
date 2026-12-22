"""spirit_when.py: the first gather at +24 (and +20) with route pull 7's patrol (the Spirit of Hunger): in the gather and at the tank from second A, against walking into it later, against a stand it never reaches.
The other 17 creatures arrive as BotGatherCapacity::Choose counts the walk (projected) or within the 24 s a recorded gather takes to its stand (recorded: ud's chain began at 18.1 s, stood at 42.3). Second 0 is the chain's start.
Columns: kill of everything, first member that ends, and the least healing (x the learned one) at which everybody lives."""
import math, beside as B, state as S, later
from castlib import P
def go(q, units, spirit, draw_real, heal=1.0, order=None):
    B.rows(q, 10, False); m = B.model(q, 10); tg = []; w = 0; last = None
    for n, p in units:
        if last: w += math.dist(S.SP[last][1:], S.SP[p[0]][1:]) / 8
        last = p[0]; tg += [[P.HP[S.SP[s][0]], S.SP[s][0], w] for s in p]
    draw = max(13, w + 4)
    if draw_real: tg = [[h, e, a * 20 / w] for h, e, a in tg]; draw = 24
    if spirit is not None: tg.append([P.HP[245855], 245855, spirit])
    mem = sorted(q.p["members"], key=lambda g: g != q.p["tank"]); mx = [B.MAXHP[q.p["members"][g][:4]] for g in mem]
    body = [(i == 0, x, x, m["rt"] if i == 0 else m["ro"] / 4, 1.0) for i, x in enumerate(mx)]
    r = P.project("cast", [tuple(x) for x in tg], body, draw, m["d1"], m["a"], False, 1.0, .5, m["heal"] * heal); B._set[0] = None; return r
for who, lvl in (("ub", 24), ("tb", 20)):
    q = B.PARTIES[who]; u = [x for x in later.packs(q, 15, range(1, 9)) if x[0] != 7]
    for real in (0, 1):
        print(f"+{lvl}, {sum(len(p) for _, p in u)} others, gather {'recorded (stand at 24 s)' if real else 'as Choose counts it'}")
        for name, a in (("Spirit from the start (0 s)", 0), ("Spirit at 10 s (reference: 28 s of the key)", 10), ("Spirit at 20 s", 20), ("Spirit at 30 s", 30), ("Spirit at 42 s (recorded)", 42), ("Spirit at 60 s", 60), ("clear of it", None)):
            r = go(q, u, a, real); ok = lambda h: (lambda x: x[0] is not None and x[1] is None)(go(q, u, a, real, h)); need = next((h / 20 for h in range(4, 81) if ok(h / 20)), None)
            print(f"  {name:44s} kill {r[0] if r[0] is not None else '-'} s, first end {('%.0f s ' % r[1] + ('tank' if r[2] == 0 else 'other')) if r[1] is not None else 'none'}, healing needed x{need}")

"""feast_line.py: the pool a member really needed for a full Feast of Misery (5 ticks), against BotGatherProjection::SpikeLine, which asks for other_spike (1337k at +24) + 5 x (other loss - own healing - share of the healer) at once.
Per Feast and member, thousands, with 7 or more creatures alive and with fewer: loss = the Feast after reductions, before shields; other = every other hit after reductions; shield = absorbed of both; back = health regained between the first
and the last tick (health change + health lost, from the hit rows); needed = the deepest point below the health at the start (nothing else), the pool that would just have lived. Ours +24 and the logs of +23 to +25."""
from feast import *
for lab, rs in (("logs +23..+25", [ref(s) for s in REFS[5:]]), ("ours +24", [ours(n) for n in P24])):
    for nm, lo, hi in (("7+ creatures", 7, 99), ("1-6 creatures", 1, 6)):
        V = []
        for r in rs:
            for g, m, x in casts(r):
                if len(x) < 5 or not lo <= len(alive(r, x[0][0])) <= hi: continue
                w = [h for h in r.hits if h[1] == g and h[9] and x[0][0] - .01 <= h[0] <= x[-1][0] + .01]; a = min(w[0][8] + w[0][6], w[0][9]); f = r.kind == "ours"
                net = lambda h: (h[5] if f else h[6] + h[7]) / 1e3
                loss = sum(net(h) for h in w if h[2] == FEAST); oth = sum(h[6] + h[7] for h in w if h[2] != FEAST) / 1e3; sh = sum(h[7] for h in w) / 1e3; lost = sum(h[6] for h in w) / 1e3
                back = lost - (a - w[-1][8]) / 1e3; V.append((loss, oth, sh, back, (a - min(h[8] for h in w)) / 1e3, w[0][9] / 1e3, (a - min(h[8] for h in w)) / w[0][9]))
        if V: print(f"{lab:14s} {nm:14s} n {len(V):3d} | loss {q([v[0] for v in V])} | other {q([v[1] for v in V])} | shield {q([v[2] for v in V])} | back {q([v[3] for v in V])} | needed {q([v[4] for v in V])} = {q([v[6] for v in V], (.5, .9, .97, 1))} of max health {q([v[5] for v in V], (.5,))}k")

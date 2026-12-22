"""archive.py: ../i1903fi/replay.py's 939 recorded +24 gathers (/tmp/fi, see there) through the merged rule with its seeds and this branch's: allowed of fought."""
import collections, ctypes, sys
from pathlib import Path
import decisions as G
sys.path[:0] = [str(G.HERE.parent / "i1903eu"), str(G.HERE.parent / "i1903fi")]
import projlib as P, replay as F
D = ctypes.c_double; OLD = {245855: 1337e3, 241816: 996e3, 241814: 618e3, 241813: 517e3}
libs = {"merged": (G.lib("merged", "/tmp/fv/before.h", (), ("-DBEFORE",)), OLD), "this branch": (G.lib("now", G.TREE / "src/server/game/Bots/BotGatherProjection.h"), G.SPIKE)}
for nm, (L, seed) in libs.items():
    for h in (204, 245, 290):
        T = collections.defaultdict(lambda: [0, 0]); L.clear()
        for e, x in P.HP.items(): L.health(e, x)
        L.caster(G.TENDER, 1.5, 3.6, 2.5, 549e3 / 5, 549e3 / 5, 0); L.caster(G.TENDER, 9.5, 31, 3.5, 0, 0, .2); [L.interrupt(*x) for x in G.KICKS]; [L.stop(*x) for x in G.STOPS]
        for f, (tg, body, draw, d1, a, lust) in F.CASES:
            t = []
            for hp, e, arr in tg: r = P.ROWS[e]; o = 0.0 if e == G.TENDER else r[1]; s = seed.get(e, 0) or 10 * o; t += [hp, e, r[0], o, s, arr, G.FROM.get(e, 0), 0, G.STACK.get(e, .18)]
            b = [x for z in body("new") for x in z]; r = [D(), D(), D()]
            t = t if nm != "merged" else t
            L.project(len(tg), (D * len(t))(*t), len(b) // 5, (D * len(b))(*b), draw, d1, a, int(bool(lust)), 1.0, .67, h * 1e3, *r); ok = r[0].value >= 0 and r[1].value < 0
            for g in ("all", "8+" if len(tg) >= 8 else "1-7"): T[g, F.cls(f)][0] += ok; T[g, F.cls(f)][1] += 1
        print(f"{nm:12s}{h}k  " + " | ".join(f"{g}: " + ", ".join("%s %d/%d" % (c, *T[g, c]) for c in ("clean", "1-2 deaths", "lost")) for g in ("all", "1-7", "8+")))

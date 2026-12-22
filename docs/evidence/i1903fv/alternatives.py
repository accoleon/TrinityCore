"""alternatives.py: what else could answer four Tenders at +24, each through cast_clock.py's simulation (casts in the fight, the server's strikes), and the 17-creature gather of route pulls
10-12 alone."""
import castlib as C, cast_clock as K
from castlib import P
import cast_sizes as Z
q = K.G["q"]; base = K.X.project; EARLY = Z.EARLY
def capped(n):
    def proj(cr, m, pools, draw): return (0, "c") if sum(c[0] == C.TENDER and c[1] > 0 for c in cr) > n else base(cr, m, pools, draw)
    return proj
for name, ver, cap, kw in (("before", "new", 9, {}), ("smaller only: casts counted, health order", "health", 9, {}), ("at most two Tenders, no other rule", "new", 2, {}), ("at most two Tenders, struck by health", "health", 2, {}), ("this branch: casters first while overrun", "cast", 9, {}),
                           ("  with the tank's stops on the walk too", "cast", 9, dict(stops=EARLY)), ("  without any stop", "cast", 9, dict(stops=[])), ("  with one interrupt fewer", "cast", 9, dict(kicks=C.KICKS[1:]))):
    K.X.project = capped(cap); r = K.run(24, ver, **kw); b = [x + l for x in r for l in K.G["LEG"]]
    print(f"{name:44s} route pull 12 dead {q(r, .5):.0f} ({q(r, .1):.0f}-{q(r, .9):.0f})  The Hoardmonger pulled {q(b, .5):.0f}, by 638 s {100 * sum(x <= 638 for x in b) / len(b):.0f}%", flush=True)
print("the 17 creatures of route pulls 10-12, and with Tenders left out (median party, 245k): kill s, first member's end, casts finished")
ids = [i for _, p in Z.Z.UNITS["10-12"] for i in p]; T = [i for i in ids if Z.Z.SP[i][0] == C.TENDER]
for key in (20, 24):
    for ver in ("health", "cast"):
        for out in (0, 1, 2):
            C.setup(key); tg = [(P.HP[Z.Z.SP[i][0]], Z.Z.SP[i][0], 0 if n < 5 else 3) for n, i in enumerate(x for x in ids if x not in T[:out])]
            r = P.project(ver, tg, Z.Z.party("new", .40, 1.1), 16., .8e6, .61, False, 1.0, .67, 245e3); c = C.counts(ver)
            print(f"  +{key} {'health order ' if ver == 'health' else 'casters first'} {len(tg)} creatures, {len(T) - out} Tenders: {c['kill']:.0f} s, {'all live' if r[1] is None else f'one ends at {r[1]:.0f} s'}, {c['finished']:.1f} finished")
C.setup(24); r = P.project("cast", [(P.HP[C.TENDER], C.TENDER, 0)], Z.Z.party("new", .40, 1.1), 4., .8e6, .61, False, 1.0, .67, 245e3); print(f"  a Tender left for later, alone: {r[0]:.0f} s")

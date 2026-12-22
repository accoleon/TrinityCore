"""effect.py: the Berry Bush's Striker on the clock to The Hoardmonger's pull, offline.
1. Whether the holder reaches the Striker before its Scavenge ends (flat walk from the pyre, 20000 draws), with the errand's bound of 40 yd and with the longer one.
2. The first gather with the Striker in it (before) and without (after), by the server's projection, at +24 and +20 (health, damage and healing need scaled by 1.1 per level).
usage: sh ../i1903fi/build.sh; python3 effect.py"""
import random, statistics as st, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent / "i1903fi")]; sys.dont_write_bytecode = True
import projlib as L, sizes as Z
rnd = random.Random(1903)
GLIDE, SETTLE, CAST, BERRY, W = 8.0, .8, 3.0, 3.0, 8.1
def walk(drawn):
    lost = n = 0; took = []; lands = []
    for _ in range(20000):
        t = rnd.uniform(0, .5) + rnd.uniform(0, .2)                      # the errand is shared every 0.5 s, the hold tried every 0.2 s
        if drawn: t += max(0, 90 - rnd.uniform(25, 40)) / W              # the old bound: only once the puller, 90 yd off the first pack, draws it
        yd = 58 + rnd.uniform(0, 12)                                     # the holder behind the puller
        sap = max(t + (yd - rnd.uniform(4, 8)) / (W * rnd.uniform(.85, 1)), GLIDE - 1.0) + rnd.uniform(0, 1.2)  # in range beside the bush or as it lands; global cooldown
        ok = sap < GLIDE + SETTLE + CAST; lost += not ok; lands.append(sap)
        if ok: took.append(sap + .5 + BERRY + rnd.uniform(0, .5))
    q = lambda x, p: sorted(x)[int(p * (len(x) - 1))]
    return lost / 20000, q(lands, .5), q(lands, .9), (q(took, .5) if took else float("nan"))
print("## The control against the end of Scavenge (11.8 s after the first player is within 60 yd)\n| errand's bound | control lands, median (90th) | berries done | bush lost |\n|---|---|---|---|")
for n, d in (("40 yd until the gather is drawn", True), ("120 yd while the guard is up", False)):
    l, a, b, c = walk(d); print(f"| {n} | {a:.1f} ({b:.1f}) s | {c:.1f} s | {l:.0%} |")
base = ({k: v for k, v in L.HP.items()}, {k: list(v) for k, v in L.ROWS.items()})
print("\n## The first gather, projection (the median party of the stored +24 runs)\n| key | gather | healing | with the Striker at 13 s | without | seconds saved |\n|---|---|---|---|---|---|")
for key in (20, 24):
    f = 1.1 ** (key - 24)
    for k in L.HP: L.HP[k] = base[0][k] * f
    for k in L.ROWS: L.ROWS[k] = [x * f for x in base[1][k]]
    def fight(ids, heal, striker):
        tg = []; w = 0; prev = None
        for p in ids:
            if prev: w += Z.near(prev, p[0])
            prev = p[0]; tg += [(L.HP[Z.SP[x][0]], Z.SP[x][0], w / 8) for x in p]
        if striker: tg.append((L.HP[241816], 241816, 13, 1))
        return L.project("new", tg, Z.party("new", .40, 1.1), max(12, w / 8 + 4), .8e6, .61, False, 1.0, .67, heal * 1e3)
    say = lambda r: "no end" if r[0] is None else f"{r[0]:.1f} s, " + ("all live" if r[1] is None else ("tank" if r[2] == 0 else "a dealer or the healer") + f" at {r[1]:.0f} s")
    for name, k in (("route pulls 1-2", (1, 2)), ("1-3", (1, 2, 3)), ("1-6", range(1, 7)), ("1-8", range(1, 9))):
        ids = [p for n, p in Z.UNITS["1-9"] if n in k]
        for heal in (204, 245, 290):
            a, b = fight(ids, heal, 1), fight(ids, heal, 0)
            print(f"| +{key} | {name} ({sum(map(len, ids))}) | {heal}k | {say(a)} | {say(b)} | {a[0] - b[0]:.1f} |" if a[0] and b[0] else f"| +{key} | {name} | {heal}k | {say(a)} | {say(b)} | - |")
    alone = L.project("new", [(L.HP[241816], 241816, 0, 1)], Z.party("new", .40, 1.1), 0, .8e6, .61, False, 1.0, .67, 245e3)
    y = L.project("new", [(L.HP[241809], 241809, 0, 1)], Z.party("new", .40, 1.1), 0, .8e6, .61, False, 1.0, .67, 245e3)
    sp = L.project("new", [(L.HP[245855], 245855, 0, 1)], Z.party("new", .40, 1.1), 0, .8e6, .61, False, 1.0, .67, 245e3)
    print(f"| +{key} | the Striker alone | 245k | {say(alone)} | not fought | {alone[0]:.1f} |\n| +{key} | a lost bush's replacement: the Yearling at bush 11000480 / the Spirit at pool 11000498 | 245k | {say(y)} / {say(sp)} | | |")

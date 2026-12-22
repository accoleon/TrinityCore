"""sizes.py [healing k ...]: the packs the rule takes of route pulls 1-9 and 10-12 for the median +24 party (0.80M on one creature, exponent 0.61, tank reach 0.40 at the stand, others
1.1, its members' own maximum health, two of three major cooldowns ready), with the merged rules and with this branch's: candidates in route order closed over 10 yd as in
`Choose`, the packs' walk at 8 yd/s, the patrol Spirit 11000504 joining at 45 s while it lives and is not taken."""
import csv, collections, math, sys
from projlib import *
DT = HERE.parent / "i1903dt"
SP = {int(r["guid"]): (int(r["id"]), float(r["position_x"]), float(r["position_y"])) for r in csv.DictReader(open(DT / "spawns.tsv"), delimiter="\t")}
ROUTE = collections.defaultdict(list)
for r in csv.DictReader(open(DT / "route.tsv"), delimiter="\t"):
    if r["map_id"] == "2825" and int(r["pull"]) <= 12: ROUTE[int(r["pull"])].append(int(r["spawn_id"]))
near = lambda a, b: math.hypot(SP[a][1] - SP[b][1], SP[a][2] - SP[b][2])
def packs(ids):
    left = list(ids); out = []
    while left:
        p = [left.pop(0)]; grew = True
        while grew:
            grew = False
            for i in list(left):
                if any(near(i, j) <= 10 for j in p): p.append(i); left.remove(i); grew = True
        out.append(p)
    return out
UNITS = {part: [(n, p) for n in ns for p in packs(ROUTE[n])] for part, ns in (("1-9", range(1, 10)), ("10-12", (10, 11, 12)))}
SPIRIT = 11000504; POOL = [1.089e6, 1.146e6, 1.05e6, 1.01e6]
def party(ver, rt, ro, own=(1.0, 1.0)):
    return [(1, 1.465e6, 1.465e6, rt if ver != "old" else rt * .87, .65 if ver == "old" else own[0])] + [(0, p, p, ro / 4, .46 if ver == "old" else own[1]) for p in POOL]


def choose(ver, left, heal, d1=.8e6, a=.61, rt=.40, ro=1.1, ready=.67, lust=False, draw=12., own=(1., 1.), prefix=True):
    """(indices taken, creatures, kill s, passed, candidates text)"""
    link = lambda x, y: any(near(i, j) <= 10 for i in x for j in y)
    best = None; last = None; txt = []
    for p in range(0, len(left) + 1):
        s = {0} | set(range(p)); grew = True
        while grew:
            grew = False
            for i in range(len(left)):
                if i not in s and any(link(left[i][1], left[j][1]) for j in s): s.add(i); grew = True
        if s == last: continue
        last = set(s); tg = []; walk = 0.; prev = None
        for i in sorted(s):
            c = left[i][1]
            if prev is not None: walk += near(prev, c[0])
            prev = c[0]; tg += [(HP[SP[x][0]], SP[x][0], walk / 8 if ver != "old" else 0) for x in c]
        dr = draw if ver == "old" else max(draw, walk / 8 + 4)
        b = party(ver, rt, ro, own); taken = {x for i in s for x in left[i][1]}
        r = project(ver, tg, b, dr, d1, a, lust, 1.0, ready, heal * 1e3); joined = False
        if SPIRIT not in taken and any(SPIRIT in u[1] for u in left) and r[0] and r[0] > 45:
            joined = True; r = project(ver, tg + [(HP[245855], 245855, 45)], b, dr, d1, a, lust, 1.0, ready, heal * 1e3)
        ok = r[0] is not None and r[1] is None
        txt.append(f"{len(tg)}{'p' if joined else ''}:{r[0]:.0f}/{'inf' if r[1] is None else f'{r[1]:.0f}' + ('t' if b[r[2]][0] else 'd')}{'+' if ok else '-'}")
        if best is None or ok: best = (s, len(tg) + joined, r[0], ok, joined)
        if not ok and len(txt) > 1: break
    return best, " ".join(txt)


def run(ver, part, heal, **kw):
    left = list(UNITS[part]); out = []; tot = 0
    while left:
        (s, n, k, ok, joined), txt = choose(ver, left, heal, **{**kw, "lust": kw.get("lust", False) and not out}); tot += k
        out.append(("+".join(str(left[i][0]) for i in sorted(s)) + ("+7p" if joined else ""), n, round(k), "" if ok else "forced", txt))
        left = [u for i, u in enumerate(left) if i not in s and not (joined and SPIRIT in u[1])]
    return out, round(tot)


if __name__ == "__main__":
    for ver, heals in (("old", (153, 204)), ("new", (204, 245, 290))):
        for h in heals:
            for part in UNITS:
                o, t = run(ver, part, h); print(f"{'merged rules' if ver == 'old' else 'this branch'} healing {h}k route pulls {part}: {t} s"); [print(f"    {p}: {n} creatures, {k} s {f} [{x}]") for p, n, k, f, x in o]

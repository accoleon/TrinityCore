"""The recorded gathers (extract.py) and the drops of a member's health in them. A drop: from one hit of a creature on, within 5 s, the most a member is below the health it had before that hit, by that creature's hits after
shields (a killing blow with its overkill), less every healing it received since. ALL(): the gathers; half(f): 0 tune, 1 judge (every second party of each recording and key level)."""
import bisect, collections, pickle, statistics as st
SETS = ("pr1", "dd", "df", "dn", "de", "dg", "dj"); W = 5.0
NAME = {241808: "Matriarch", 241809: "Yearling", 245855: "Spirit", 241813: "Gatherer", 241814: "Tender", 241816: "Striker", 245752: "berry Striker"}
mult = lambda k: 1.07 ** max(min(k, 10) - 1, 0) * 1.1 ** max(k - 10, 0)
def ALL(sets=SETS):
    F = [f for k in sets for f in pickle.load(open(f"/tmp/gp/g_{k}.pkl", "rb"))]; rank = collections.defaultdict(list)
    for f in F:
        if f["key"] not in rank[f["key"][0], f["level"]]: rank[f["key"][0], f["level"]].append(f["key"])
    for f in F: f["half"] = rank[f["key"][0], f["level"]].index(f["key"]) % 2; f["tank"] = next((m for m, r in f["role"].items() if r == "t"), None)
    return F
def drops(f, until=None):
    """{(creature, member): [(s, entry, drop, health before, loss to the creature, loss to the rest, healing, total drop, shields)]}, one per first hit in 5 s of the creature on a member other than the tank"""
    out = collections.defaultdict(list); by = collections.defaultdict(list)
    for t in f["taken"]:
        if t[1] != f["tank"] and (until is None or t[0] <= until): by[t[1]].append((t[0], 0, t))
    for h in f["heals"]:
        if h[2] != f["tank"]: by[h[2]].append((h[0], 1, h))
    for m, ev in by.items():
        ev.sort(key=lambda e: e[:2]); hits = collections.defaultdict(list)
        for i, (s, k, r) in enumerate(ev):
            if not k and r[2] and r[5] + r[6] > 0: hits[r[2]].append(i)
        for u, idx in hits.items():
            last = -9
            for i in idx:
                s0 = ev[i][0]
                if s0 - last < W: continue
                last = s0; own = rest = heal = shield = 0.0; drop = total = 0.0; r0 = ev[i][2]; before = r0[7] + r0[5] if not r0[9] else None
                for s, k, r in ev[i:]:
                    if s - s0 >= W: break
                    if k: heal += r[3]; continue
                    if r[2] == u: own += r[5]; shield += r[6]
                    else: rest += r[5]
                    drop = max(drop, own - heal); total = max(total, own + rest - heal)
                    if r[9]: break
                out[u, m].append((s0, r0[3], drop, before, own, rest, heal, total, shield))
    return out
def alive(f, s): return sum(l[0] <= s <= l[1] for l in f["life"].values() if l[2] in NAME)
def q(v, *ps):
    v = sorted(v); return [v[min(len(v) - 1, int(p * len(v)))] for p in ps] if v else [0] * len(ps)

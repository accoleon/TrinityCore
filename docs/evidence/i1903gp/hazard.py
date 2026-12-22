"""hazard.py: +24: how often the first death of a gather comes, per 30 s, by the creatures standing and whether a Spirit of Hunger stands (seconds up to the first death); all recordings and party run 1 alone;
what a gather with deaths costs: members lost, its fight's length and the seconds from its end to the party's next fight."""
from common import *
BINS = ((1, 2), (3, 5), (6, 8), (9, 11), (12, 40))
def table(F, lv=24):
    E = collections.Counter(); S = collections.Counter()
    for f in F:
        if f["level"] != lv: continue
        end = f["deaths"][0][0] if f["deaths"] else f["o"]["fight_s"]; L = [l for l in f["life"].values() if l[2] in NAME]
        for s in range(0, int(end) + 1):
            al = [l[2] for l in L if l[0] <= s <= l[1]]
            if al: S[bin_(len(al)), 245855 in al] += min(1, max(end - s, 0))
        if f["deaths"]:
            al = [l[2] for l in L if l[0] <= end <= l[1]]
            if al: E[bin_(len(al)), 245855 in al] += 1
    return E, S
bin_ = lambda n: next(i for i, (a, b) in enumerate(BINS) if a <= n <= b)
def rate(E, S, n, spirit):
    """first deaths a second; a bin under 60 s of one kind takes both kinds'"""
    i = bin_(n); k = (i, spirit)
    if S[k] < 60: return (E[i, True] + E[i, False] + .5) / (S[i, True] + S[i, False] + 30)
    return (E[k] + .5) / (S[k] + 30)
if __name__ == "__main__":
    F = ALL(); import math
    for nm, G in (("all", F), ("party run 1", [f for f in F if f["key"][0] == "pr1"])):
        for lv in (24, 20):
            E, S = table(G, lv); print(f"{nm} +{lv}: first deaths / seconds = chance within 30 s;", "; ".join(f"{a}-{b} standing {'with' if sp else 'without'} a Spirit {E[i, sp]}/{S[i, sp]:.0f} = {100 * (1 - math.exp(-30 * rate(E, S, a, sp))):.0f}%" for i, (a, b) in enumerate(BINS) for sp in (False, True) if S[i, sp] >= 20))
    by = collections.defaultdict(list)
    for f in F: by[f["key"]].append(f)
    T = collections.defaultdict(list)
    for v in by.values():
        v.sort(key=lambda f: f["tkey"])
        for f, g in zip(v, v[1:]):
            if f["level"] == 24: T[min(len({n for _, n in f["deaths"]}), 3)].append((f["o"]["fight_s"], g["tkey"] - f["tkey"] - f["o"]["fight_s"], len(f["life"])))
    for k, v in sorted(T.items()): print(f"+24, {k}{'+' if k == 3 else ''} members lost: {len(v)} gathers, fight s {q([x[0] for x in v], .5)[0]:.0f}, then until the next fight s 25/50/75% " + "/".join("%.0f" % x for x in q([x[1] for x in v], .25, .5, .75)))

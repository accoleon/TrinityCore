"""outcomes.py: projected first end against the recorded first death: the logged answers, then the met creatures with the rows in force through the build before and now."""
import sys
from lib import *
def table(name, ends, G):
    T = collections.defaultdict(lambda: [0, 0, 0, 0])
    for f, e in zip(G, ends):
        d = died(f) is not None
        for g in ((f["level"], size(len(met(f)))), (f["level"], "all")): T[g][(0 if d else 2) + (not e)] += 1
    print(name); print("   key creatures | gathers | died: foreseen, projected alive | lived: projected dead, projected alive")
    for g in sorted(T, key=lambda g: (g[0], ["1-3", "4-7", "8-11", "12+", "all"].index(g[1]))): a = T[g]; print(f"   +{g[0]} {g[1]:5s} {sum(a):4d} | {a[0]:3d} {a[1]:3d} | {a[2]:3d} {a[3]:3d}")
if __name__ == "__main__":
    G = [f for f in F if met(f)]; ended = lambda r: r[0] is None or r[1] is not None
    table("logged in the decide row (the chosen gather's own creatures)", [f["d"]["proj_survival_s"] >= 0 or f["d"]["proj_kill_s"] < 0 for f in G], G)
    for nm, L in (("before", BEFORE()), ("now", NOW())):
        R = [ask(L, f) for f in G]; table(f"{nm}: the met creatures", [ended(r) for r in R], G)
        dt = [r[1] - died(f) for f, r in zip(G, R) if r[1] and died(f) is not None]; print("   projected end less recorded death, s, 10/50/90 %:", [round(x) for x in q(dt, .1, .5, .9)], "same role:", sum(r[2] == f["role"][next(n for s, n in f["deaths"] if s >= 0)] for f, r in zip(G, R) if r[1] and died(f) is not None), "of", len(dt))
        low = [min([100 * t[7] / t[8] for t in f["taken"] if f["role"][t[1]] != "t" and t[8] and 0 <= t[0]] or [100]) for f, r in zip(G, R) if ended(r) and died(f) is None]; print("   projected dead but lived, the lowest health of a member other than the tank, 10/50/90 %:", [round(x) for x in q(low, .1, .5, .9)])
        low = [min([100 * t[7] / t[8] for t in f["taken"] if f["role"][t[1]] != "t" and t[8] and 0 <= t[0]] or [100]) for f, r in zip(G, R) if not ended(r) and died(f) is None]; print("   projected alive and lived, the same:", [round(x) for x in q(low, .1, .5, .9)])

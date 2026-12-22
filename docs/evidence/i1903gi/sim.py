"""sim.py [N]: ../i1903ex's simulated seconds to the death of route pull 12 (../i1903fv/cast_clock.py's: the server's projection, casts, target order) with what it left out: the healer's
mana (mana.py: a second costs .10 / .20 / .30 % with 1-2 / 3-7 / 8 and more creatures; 1.8 % come back while nobody fights) and the rules that read it. The overlap asks the projection with
the tank's walk (8 yd/s) before the next pack stands. The cap counts whole creatures: each by the share of its health it has left. Expected deaths: hazard.py's and margin.py's share of 30 s windows with a death, by the creatures alive, summed over the seconds.
Assumed: no death's delay, no wipe, gathers as the projection sizes them, straight walks at 8.1 yd/s."""
import sys, statistics as st
from pathlib import Path
HERE = Path(__file__).resolve().parent; sys.path[:0] = [str(HERE.parent / "i1903fv")]
import cast_clock as K
X, S, C = K.X, K.S, K.C
HAZ = {20: [(2, .03), (5, .06), (8, .08), (11, .02), (99, .58)], 24: [(2, .03), (5, .04), (8, .09), (11, .30), (99, .69)]}
R = {}
text = K.G["src"]
for a, b in (("go = not fighting", "go = not fighting and not HOLD()"), ("if fighting and not go and overlap and t - since >= age", "if fighting and not go and overlap and MANA('ask') and t - since >= age"),
             ("go = dead_in <= 4", "go = dead_in <= 4 and MANA('leave')"), ("math.dist(pos, CEN[cand]) > 80", "math.dist(pos, CEN[cand]) > REACH()"),
             ("if project(cr, m, pools, 0) is None: go = True", "if sum(c[1] / HP[c[0]] for c in fighting if c[1] > 0) + sum(len(IDS[u]) for u in group) <= CAP() and OV(cr, m, pools, math.dist(pos, CEN[cand])): go = True"),
             ("else: idle += .5;", "else: idle += .5; REST();")):
    assert text.count(a) == 1, a; text = text.replace(a, b)
Y = X.__class__("overlap_sim2"); Y.__file__ = X.__file__; exec(compile(text, "overlap_sim2", "exec"), Y.__dict__)
Y.HP = X.HP; M = {"mana": 1.0, "haz": 0.0}
def ready(kind):
    m = M["mana"]
    return m >= .95 if R["mana"] == "95" else m >= .25 if kind == "ask" else m >= .25 + 60 * .0035
Y.MANA = ready; Y.HOLD = lambda: M["mana"] < (.95 if R["hold"] == "95" else .25 + 60 * .0035); Y.REACH = lambda: R["reach"]; Y.CAP = lambda: R["cap"]
def rest(): M["mana"] = min(1, M["mana"] + .5 * .018)
Y.REST = rest
def ov(cr, m, pools, yd):
    k = K.G["proj"](cr, dict(m, draw=max(m["draw"], yd / 8 + 4)) if R["walk"] else m, pools, 0)
    if k is not None: return False
    return R["mana"] == "95" or M["mana"] - .0035 * 70 >= .25
Y.OV = ov; Y.project = K.G["proj"]
real = K.hit
def hit(al, dmg):
    if S.get("live"):
        n = len(al); M["mana"] = max(0, M["mana"] - .5 * (.001 if n < 3 else .002 if n < 8 else .003)); M["haz"] += .5 / 30 * next(h for c, h in HAZ[R["key"]] if n <= c); M["low"] += .5 * (n < 3); M["n"] += .5 * n
    real(al, dmg)
Y.hit = hit
def run(key, n, trace=False, **kw):
    R.update(dict(key=key, mana="95", hold="95", reach=80, cap=99, walk=0, ov=1), **kw); C.setup(key); k = 1.1 ** (key - 24); L = K.L
    for e in K.BASE: X.HP[e] = K.BASE[e] * k
    K.G["VER"] = "cast"; out = []
    for i, m in enumerate(K.G["M"][:n]):
        m["heal"] = (204, 245, 290)[i % 3] * 1e3; S.update(live=True, order="server", t=0.0, slot={}, all=[]); L.clock_new(); M.update(mana=1.0, haz=0.0, low=0.0, n=0.0)
        r = Y.play(m, "new", R["ov"], 1, trace=trace, ahead=2); out.append((r[0], r[1], M["low"], M["haz"], M["mana"], M["n"] / r[0]))
    return out
N = dict(mana="new", walk=1, hold="new")
VAR = [("no overlap at all", dict(ov=0)), ("merged rules (95% mana, 80 yd)", {}), ("+ mana for the fight", dict(mana="new", walk=1)), ("+ mana for the fight, no walk projected", dict(mana="new")), ("+ the hold between pulls too", N),
       ("+ 120 yd", dict(N, reach=120)), ("+ at most 14 creatures' health", dict(N, reach=120, cap=14)), ("+ at most 11", dict(N, reach=120, cap=11)), ("+ at most 8", dict(N, reach=120, cap=8)), ("this branch (11, 80 yd)", dict(mana="new", walk=1, cap=11)), ("+ at most 11, 80 yd, no walk projected", dict(mana="new", cap=11)), ("+ at most 11, 100 yd", dict(N, cap=11, reach=100))]
if __name__ == "__main__":
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 100
    for key in (20, 24):
        print(f"\n+{key}: route pull 12 dead, s (10-90%) | nobody fights | 1-2 alive | creatures a second | expected deaths | mana at the end")
        for name, kw in VAR:
            o = run(key, n, **kw); q = lambda i, p=.5: sorted(x[i] for x in o)[int(p * (len(o) - 1))]
            print(f"{name:36s} {q(0):.0f} ({q(0, .1):.0f}-{q(0, .9):.0f}) | {q(1):.0f} | {q(2):.0f} | {q(5):.1f} | {st.mean(x[3] for x in o):.1f} | {100 * q(4):.0f}%", flush=True)

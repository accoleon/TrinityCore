"""replay.py: every recorded gather (extract.py) through the merged rules and this branch's: which kills it would allow, which lost fights refuse. Targets: the creatures the party
hit, at their first contact; the decide row's d1, exponent, draw, lust, reach and shares; every member's own maximum health."""
import collections, pickle, statistics as st, sys
import ours_need as O
from projlib import *
F = [f for k in O.SETS for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl", "rb"))]


def fight(f):
    d = f["d"]; mx = {}
    for t in f["taken"]:
        if t[8]: mx.setdefault(t[1], []).append(t[8])
    mx = {m: sorted(v)[len(v) // 2] for m, v in mx.items()}
    dm = st.median(mx[m] for m in mx if f["role"][m] != "t") if any(f["role"][m] != "t" for m in mx) else 1.08e6
    mem = [x.split(":") for x in d["members"].split()]; inc = {m[0]: float(m[2][:-1]) + .01 for m in mem if m[1] != "t"}; s = sum(inc.values())
    tg = [(HP[z[2]], z[2], max(0, z[0])) for z in f["life"].values() if z[2] in HP and z[3] > .02 * HP[z[2]]]
    if not tg or not any(m[1] == "t" for m in mem): return None
    t0 = min(x[2] for x in tg); tg = [(h, e, a - t0) for h, e, a in tg]; draw = d["proj_draw_s"]
    corr = 1 / (1 - .65 * min(.5, draw / max(f["o"]["fight_s"], 20)))
    def body(ver): return [(m[1] == "t", mx.get(m[0], 1.4657e6 if m[1] == "t" else dm), mx.get(m[0], 1.4657e6 if m[1] == "t" else dm), d["tank_reach"] * (corr if ver != "old" else 1) if m[1] == "t" else d["other_reach"] * inc[m[0]] / s, (.65 if m[1] == "t" else .46) if ver == "old" else 1.0) for m in mem]
    return tg, body, draw, d["d1"], d["aoe_exp"], d["lust"]


CASES = [(f, x) for f in F if (x := fight(f))]
def cls(f): return "lost" if f["o"]["outcome"] != "kill" or len(f["deaths"]) >= 3 else "clean" if not f["deaths"] else "1-2 deaths"


if __name__ == "__main__":
    for ver, heals in (("old", (153, 204)), ("new", (204, 245, 290)), ("m1.25", (204, 245, 290)), ("m1.0", (204, 245, 290))):
        for h in heals:
            C = collections.defaultdict(lambda: [0, 0])
            for f, (tg, body, draw, d1, a, lust) in CASES:
                r = project(ver, tg, body(ver), draw, d1, a, lust, 1.0, .67, h * 1e3); ok = r[0] is not None and r[1] is None; n = len(tg)
                for g in ("all", "8+" if n >= 8 else "5-7" if n >= 5 else "1-4"):
                    C[g, cls(f)][0] += ok; C[g, cls(f)][1] += 1
            print(f"{ver:6s}{h}k", "  ".join(f"{g}: " + ", ".join(f"{c} {C[g, c][0]}/{C[g, c][1]}" for c in ("clean", "1-2 deaths", "lost")) for g in ("all", "1-4", "5-7", "8+")))
    # by archive (dg and dj were not read when the merged rules' constants were set), and the balance
    print("this branch at 245k, 8 and more creatures, by archive (allowed / fought):")
    for k in O.SETS:
        C = collections.defaultdict(lambda: [0, 0])
        for f, (tg, body, draw, d1, a, lust) in CASES:
            if f["key"][0] != k or len(tg) < 8: continue
            r = project("new", tg, body("new"), draw, d1, a, lust, 1.0, .67, 245e3); C[cls(f)][0] += r[0] is not None and r[1] is None; C[cls(f)][1] += 1
        print("  ", k, {c: "%d/%d" % tuple(v) for c, v in C.items()})
    P = collections.defaultdict(lambda: [0, 0, 0.])
    for f, (tg, body, draw, d1, a, lust) in CASES:
        r = project("new", tg, body("new"), draw, d1, a, lust, 1.0, .67, 245e3); n = len(tg)
        if r[0] is None or r[1] is not None: continue
        b = ("8+" if n >= 8 else "5-7" if n >= 5 else "1-4") + (" with a Spirit" if any(e == 245855 for _, e, _ in tg) else ""); P[b][0] += 1; P[b][1] += cls(f) == "lost"; P[b][2] += f["o"]["fight_s"]
    print("allowed gathers: how often they were lost, and their mean seconds"); [print(f"   {b}: {v[1]}/{v[0]} = {100 * v[1] / v[0]:.0f}%, {v[2] / v[0]:.0f} s") for b, v in sorted(P.items())]

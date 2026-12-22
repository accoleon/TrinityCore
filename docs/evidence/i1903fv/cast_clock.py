"""cast_clock.py: ../i1903ea/gather_values.py's simulated seconds to the death of route pull 12 and to The Hoardmonger's pull, with the Tenders' casts in the fight itself (their Healing
Breezes give the creatures health back) whatever the rule that chose the gathers; at +15, +20 and +24. No death, wipe or cooldown use: a lower bound."""
import ctypes, castlib as C, statistics as st
from castlib import P
src = (C.HERE.parent / "i1903ea" / "gather_values.py").read_text().split("def row(")[0].replace("Path(__file__).resolve().parent.parent", "C.HERE.parent").replace("RS = (1.03, 1.05, 1.07, 1.1, 1.15, 1.2)", "RS = ()").replace("P.project(VER", "C.project(VER")
G = {"C": C, "__name__": "g"}; exec(compile(src, "gather_values", "exec"), G); X = G["X"]; L = P.LIB["cast"]; L.clock_step.argtypes = [ctypes.c_double, ctypes.c_int, ctypes.POINTER(ctypes.c_double), ctypes.POINTER(ctypes.c_int), ctypes.POINTER(ctypes.c_double)]
BASE = dict(X.HP); S = {}


def hit(al, dmg):
    """X.play's half second: the casts step first, then 30% of the damage falls where the server strikes: a Spirit (its spike takes a whole pool), a Tender while they overrun the
    party (this branch), the most health. ORDER = "least": on the least health, as i1903ex assumed."""
    if not S.get("live"): return
    S["t"] += .5
    for c in al:
        if id(c) not in S["slot"]: S["slot"][id(c)] = len(S["all"]); S["all"].append(c)
    a = S["all"]; n = len(a); h = (ctypes.c_double * n)(*[max(0, c[1]) for c in a]); over = L.clock_step(S["t"], n, h, (ctypes.c_int * n)(*[c[0] for c in a]), (ctypes.c_double * n)(*([S["t"]] * n)))
    for c, x in zip(a, h):
        if c[1] > 0: c[1] = x
    low = min(al, key=lambda c: c[1]) if S["order"] == "least" else max(al, key=lambda c: (c[0] == 245855, bool(over) and G["VER"] == "cast" and c[0] == C.TENDER, c[1]))
    for c in al: c[1] -= dmg * .7 / len(al)
    low[1] -= dmg * .3
X.hit = hit


def run(key, ver, ov=1, truth=True, order="server", **kw):
    C.setup(key, **kw); k = 1.1 ** (key - 24)
    for e in BASE: X.HP[e] = BASE[e] * k
    G["VER"] = ver; r = []
    for i, m in enumerate(G["M"]):
        m["heal"] = (204, 245, 290)[i % 3] * 1e3
        if not truth: L.clear()
        S.update(live=True, order=order, t=0.0, slot={}, all=[]); L.clock_new(); r.append(X.play(m, "new", ov, 1, ahead=2)[0])
        if not truth: C.setup(key, **kw)
    return r


if __name__ == "__main__":
    q = G["q"]
    for key in (15, 20, 24):
        for ov in (1, 0):
            for name, ver, truth, order in (("before, no casts, least health struck", "new", False, "least"), ("before, no casts", "new", False, "server"), ("before, casts in the fight", "new", True, "server"), ("casts counted, health order", "health", True, "server"), ("this branch", "cast", True, "server")):
                r = run(key, ver, ov=ov, truth=truth, order=order); b = [x + l for x in r for l in G["LEG"]]
                print(f"+{key} {'with' if ov else 'without'} overlap  {name:38s} route pull 12 dead {q(r, .5):.0f} ({q(r, .1):.0f}-{q(r, .9):.0f})  The Hoardmonger pulled {q(b, .5):.0f} ({q(b, .1):.0f}-{q(b, .9):.0f}), by 638 s {100 * sum(x <= 638 for x in b) / len(b):.0f}%", flush=True)

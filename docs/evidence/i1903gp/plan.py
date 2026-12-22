"""plan.py: +24: what a gather is expected to cost. Seconds at the party's own pace (exposure in project.cpp) by creatures standing, the chance of a first death from the recordings (hazard.py) over them, and
a death's cost: the recordings' further seconds and members lost of a gather of that size with a death.
1. party run 1's pull decisions, the rule before and now (decide.py). 2. The first gather with route pull 7's Spirit of Hunger from the start (killed first), joining later, or kept out, and on to the end of route pull 12."""
import itertools, math, sys
import decide as X, hazard as Z
from model import *
G = X.G; F = ALL(); E, S = Z.table(F); L = NOW(); SP = 245855
by = collections.defaultdict(list); [by[f["key"]].append(f) for f in F if f["level"] == 24]; T = collections.defaultdict(list)
for v in by.values():
    v.sort(key=lambda f: f["tkey"])
    for f, g in zip(v, v[1:]): n = sum(l[2] in NAME for l in f["life"].values()); T["8+" if n >= 8 else "1-7", bool(f["deaths"])].append((g["tkey"] - f["tkey"] - f["o"]["fight_s"], len({m for _, m in f["deaths"]})))
COST = {k: (st.median(x[0] for x in T[k, True]) - st.median(x[0] for x in T[k, False]), st.mean(x[1] for x in T[k, True])) for k in ("1-7", "8+")}
LOST = {}
for k in ("1-7", "8+"):
    x = [f for v in by.values() for f in v if f["deaths"] and ("8+" if sum(l[2] in NAME for l in f["life"].values()) >= 8 else "1-7") == k]; w = [f for f in x if f["o"]["outcome"] != "kill"]; LOST[k] = (len(w) / len(x), st.mean(min(1, f["o"]["alive"] / max(1, f["o"]["chosen"])) for f in w), len(w), len(x))
def expect(targets, body, draw, d1, a, lust, burst):
    """targets [(health, entry, arrive)] at +24 -> (kill s, chance of a first death, expected further s: the deaths' cost and what is fought again, expected members lost)"""
    setup(L, 1.0); t = [y for h, e, ar in targets for y in (h, e, 0, 0, NEW["spike"].get(e, 0), ar, 0, 0, .17, 0)]; b = [y for z in body for y in z]; s = (D * 80)(); L.exposure.restype = D
    k = L.exposure(len(targets), (D * len(t))(*t), len(body), (D * len(b))(*b), D(draw), D(d1), D(a), int(lust), D(1.0), D(burst), SP, s)
    h = sum(s[2 * n + m] * Z.rate(E, S, n, bool(m)) for n in range(1, 40) for m in (0, 1)); p = 1 - math.exp(-h); z = "8+" if len(targets) >= 8 else "1-7"; c = COST[z]; w = p * LOST[z][0] * LOST[z][1]
    # of a lost gather (wipe or reset) the creatures still alive are fought again, with the same chances
    return k, p, (k + p * c[0]) / (1 - w) - k, p * c[1] / (1 - w)
def model(R, dec):
    """the median +24 party of these decide rows"""
    f = lambda k: st.median(d[k] for d in dec); return dict(d1=f("d1"), a=f("aoe_exp"), rt=f("tank_reach"), ro=f("other_reach"), ot=f("tank_own"), oo=f("other_own"), heal=f("party_heal"), draw=max(f("proj_draw_s"), 9), lust=False, burst=f("burst_ready"))
def body(m): return [(True, 1.4657e6, 1.4657e6, m["rt"], m["ot"])] + [(False, x, x, m["ro"] / 4, m["oo"]) for x in (1.0505e6, 1.1005e6, 1.05e6, 1.146e6)]
def arrive(units, spirit=None, scale=1.0):
    tg = []; w = 0.0; f = None
    for P in units:
        if f: w += G.dist(f, P[0])
        f = P[0]; tg += [(HP[G.SP[x][0]], G.SP[x][0], w / 8 * scale) for x in P]
    if spirit is not None: tg.append((HP[SP], SP, spirit))
    return tg, max(w / 8 * scale + 4, 9)
def ask(tg, m, draw, P=NEW, lib_=None):
    c = dict(tg=tg, body=body(m), rows={e: (G.SEED[e][0], 0.0 if e == TENDER else G.SEED[e][1]) for e in HP}, k=1.0, draw=max(draw, 9), d1=m["d1"], a=m["a"], lust=m["lust"], burst=m["burst"], heal=m["heal"]); return run(lib_ or L, c, P)
def split(units, m, spirits=True):
    """as BotGatherCapacity::Choose: the largest prefix that lives, then the next from what is left"""
    out = []; u = list(units)
    while u:
        k = 1
        for j in range(1, len(u) + 1):
            tg, dr = arrive(u[:j]); r = ask(tg, m, dr)
            if r[0] is None or r[1] is not None: break
            k = j
        out.append(u[:k]); u = u[k:]
    return out
if __name__ == "__main__":
    print("a gather with a death costs further s, members:", {k: (round(v[0]), round(v[1], 1)) for k, v in COST.items()}); print("of the gathers with a death lost, and the share of their creatures left alive:", {k: f"{v[2]}/{v[3]}, {v[1]:.2f}" for k, v in LOST.items()})
    R = G.Rec(X.DB, 50, "/tmp/gp/pr1.pkl"); H_ = X.heals(X.DB, 50)
    for nm, lib_, rows, now in (("before", BEFORE(), X.Rows(G.SPIKE, G.FROM), False), ("now", L, X.Rows(G.SPIKE, G.FROM, NEW["drop"]), True)):
        O = [o for o in X.replay(R, lib_, rows, H_, now) if R.lv[o["p"]] == 24]; n = sec = pr = ex = ml = 0; big = collections.Counter()
        for o in O:
            d = o["d"]; tg = [(HP.get(e, 25e6), e, i * 3.0) for i, e in enumerate(o["tg"])]; k, p, x, y = expect(tg, G.bodies(R, d, o["p"]), max(9, 3.0 * len(tg)), d["d1"], d["aoe_exp"], d["lust"], d["burst_ready"]); n += len(tg); sec += k; pr += p; ex += x; ml += y
            big["12+" if len(tg) >= 12 else "8-11" if len(tg) >= 8 else "1-7", "Spirit" if SP in o["tg"] else "-"] += 1
        print(f"1. {nm}: {len(O)} decisions, {n} creatures, {sec / n:.1f} s a creature, expected gathers with a death {pr:.1f} = {100 * pr / n:.1f} per 100 creatures, members lost {100 * ml / n:.0f} per 100, with the deaths' cost {(sec + ex) / n:.1f} s a creature; sizes {dict(big)}")
    dec = [d for t, p, ty, d in R.ev if ty == "capacity" and d["result"] == "decide" and R.lv.get(p) == 24 and p in R.K]; first = {}; [first.setdefault(p, d) for t, p, ty, d in R.ev if ty == "capacity" and d["result"] == "decide" and R.lv.get(p) == 24]
    end = {p: max((R.dead[p][x] - R.K[p]) / 1e3 for x in G.CH[21] if G.ROUTE.get(x, 99) in (10, 11, 12) and x in R.dead[p]) for p in R.K if R.lv[p] == 24 and all(x in R.dead[p] for x in G.CH[21] if G.ROUTE.get(x, 99) in (10, 11, 12))}; print("recorded, route pull 12 dead, s:", {p: round(v) for p, v in end.items()})
    fresh = model(R, list(first.values())); fresh["lust"] = True; later = model(R, [d for d in dec if d["chain"] == 21] or dec)
    print("the fresh party", {k: round(v, 2) for k, v in fresh.items()}); print("the party at route pull 10", {k: round(v, 2) for k, v in later.items()})
    a = G.units([s for s in G.CH[12] if s in G.SP and 1 <= G.ROUTE.get(s, 99) <= 9]); b = G.units([s for s in G.CH[21] if s in G.SP and 10 <= G.ROUTE.get(s, 99) <= 12])
    one = [P for k in sorted(a) for P in a[k]]; two = [P for k in sorted(b) for P in b[k]]; lab = lambda P: "".join(sorted(NAME[G.SP[x][0]][0 if G.SP[x][0] != 241814 else slice(0, 2)] for x in P))
    pat = [P for P in one if any(G.SP[x][0] == SP for x in P)]; rest = [P for P in one if P not in pat]; print("route pulls 1-9:", " ".join(map(lab, one)), "| 10-12:", " ".join(map(lab, two)))
    print("2. the first gather, others", sum(map(len, rest)), "| projected kill s, first end s | healing needed (x) | chance of a first death, members lost")
    base = {}
    for nm, sp in (("Spirit from the start", 0), ("Spirit at 10 s (the reference)", 10), ("Spirit at 20 s", 20), ("Spirit at 30 s", 30), ("Spirit at 42 s (recorded)", 42), ("kept out", None)):
        for who, u in (("all others", rest), ("the largest prefix that lives without it", split(rest, fresh)[0])):
            tg, dr = arrive(u, sp); r = ask(tg, fresh, dr); need = next((h / 20 for h in range(4, 81) if (lambda x: x[0] is not None and x[1] is None)(ask(tg, dict(fresh, heal=fresh["heal"] * h / 20), dr))), None)
            e = expect(tg, body(fresh), dr, fresh["d1"], fresh["a"], True, fresh["burst"]); base[nm, who] = e
            print(f"   {nm:32s} {who:42s} {len(tg):2d}: {r[0]:.0f}, {'lives' if r[1] is None else '%.0f %s' % (r[1], 'tank' if r[2] == 0 else 'other')} | {need} | {100 * e[1]:.0f}%, {e[3]:.1f}")
    print("to the end of route pull 12 (kills, 25 s of walks a gather after the first; + the deaths' cost):")
    WALK = 25.0
    def whole(plan, m1=fresh):
        s = p = x = y = 0.0; q_ = 1.0
        for i, (tg, dr) in enumerate(plan):
            m = m1 if i == 0 else later; e = expect(tg, body(m), dr, m["d1"], m["a"], m["lust"], m["burst"]); s += e[0] + (WALK if i else 0); x += e[2]; y += e[3]; q_ *= 1 - e[1]
        return f"{'+'.join(str(len(t)) for t, _ in plan):22s} {s:.0f} s, no death at all {100 * q_:.0f}%, members lost {y:.1f}, with the deaths' cost {s + x:.0f} s"
    late = split(two, later); sizes = [arrive(u) for u in late]
    alone = [([(HP[SP], SP, 0.0)], 9.0)]
    print("   the Spirit from the start, all    ", whole([arrive(rest, 0)] + sizes))
    print("   the Spirit at 10 s, all           ", whole([arrive(rest, 10)] + sizes))
    print("   it walks in at 42 s (recorded)    ", whole([arrive(rest, 42)] + sizes))
    f1 = split(rest, fresh); print("   kept out, as the rule sizes, then alone", whole([arrive(u) for u in f1] + alone + sizes))
    print("   kept out, all others, then alone  ", whole([arrive(rest)] + alone + sizes))
    sm = split(one, fresh); print("   as the rule splits all of 1-9     ", whole([arrive(u) for u in sm] + sizes))
    print("   the Spirit first and alone, then the others", whole(alone + [arrive(u) for u in split(rest, fresh)] + sizes))
    for cap in (13, 11, 8):
        def capped(units):
            o = []; c = []
            for P in units:
                if c and sum(map(len, c)) + len(P) > cap: o.append(c); c = []
                c.append(P)
            return o + [c]
        print(f"   kept out, at most {cap:2d} a gather, then alone", whole([arrive(u) for u in capped(rest)] + alone + [arrive(u) for u in capped(two)]))

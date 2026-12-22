"""sizes.py: 1. every +24 and +20 decision of party run 1 and 2: the creatures the rule before, the rule now and flat bounds of 11 and 8 take (whole packs in route order, the server's candidates), each costed by the same
yardstick (now's damage curve for the seconds, ../i1903gp/hazard.py's rates of a first death by creatures standing (+20: with party run 2), ../i1903gp/plan.py's cost of a death). 2. +24: the median fresh party from the start to the end of route pull 12."""
import math, sys
from rule import *
import rule as RU, plan as P, decide as X
G = X.G; HZ = P.Z; E, S = P.E, P.S; E20, S20 = HZ.table(P.F + [f for f in LS.F if f['key'][0] != 'pr1'], 20); CU = curves(); RT = "/home/accoleon/wowmidnight-runtime/evidence/"
SETS = (("pr1", RT + "i1903ea/party-run-1.sqlite", 50, "/tmp/gp/pr1.pkl"), ("w1", RT + "i1903gw/work/run2.sqlite", 5, "/tmp/gw/pk/r5.pkl"), ("w2", RT + "i1903gw/work/run2.sqlite", 6, "/tmp/gw/pk/r6.pkl"))
names = {}; MODE = None; SEQ = {}
def curve(key, p, d):
    """the curve now's build holds at the decision: that of the party's last gather with one up to it"""
    own = {k[-1]: v for k, v in CU.items() if k[0] == key and who.get(k[:-1]) == p}; s = [q for q in own if q <= d["seq"]]; return own[max(s)] if s and d["seq"] > 1 else SEEDS
who = {f["key"]: f["tank"][-2:] for f in LS.F}
def project(L, R, d, p, tg, rows, draw):
    if MODE[0] == "flat": return (1.0, -1.0) if len(tg) <= MODE[1] else (1.0, 0.0)
    if len(MODE) > 1 and len(tg) > MODE[1]: return 1.0, 0.0
    k = d["key_level"]; x = mult(k) / mult(24); L.clear()
    for e, h in R.health.items(): L.health(e, h * mult(k))
    L.caster(TENDER, 1.5, 3.6, 2.5, 549e3 * x / 5, 549e3 * x / 5, 0); L.caster(TENDER, 9.5, 31, 3.5, 0, 0, .2); [L.interrupt(*y) for y in G.KICKS]; [L.stop(*y) for y in G.STOPS]
    if L.now: L.summon(SPIRIT, EFFIGY, 5.5, 25.5, EFFIGY_HP * x)
    t = []
    for s, a in tg:
        e = G.SP[s][0]; tk, ot, sp, fr = rows(e, k); t += [R.health.get(e, 1.5e6) * mult(k), e, tk, ot, sp if sp > 0 else 10 * ot, a, fr, 0, .17, rows.dropof(e, k)]
    b = [y for z in G.bodies(R, d, p) for y in z]; r = [D(), D(), D()]; M_, a_ = curve(R.key, p, d) if L.now else (d["damage_mult"], d["aoe_exp"])
    L.project(len(tg), (D * len(t))(*t), len(b) // 5, (D * len(b))(*b), draw, d["d1"] / d["damage_mult"] * M_, a_, int(d["lust"]), GAIN[L.now], d["burst_ready"], d["party_heal"], *r); return r[0].value, r[1].value
def expect(tg, body, draw, d1, a, lust, burst, k=1.0):
    setup(NOWL, k); t = [y for h, e, ar in tg for y in (h, e, 0, 0, NEW["spike"].get(e, 0), ar, 0, 0, .17, 0)]; b = [y for z in body for y in z]; s = (D * 80)()
    sec = NOWL.exposure(len(tg), (D * len(t))(*t), len(body), (D * len(b))(*b), D(draw), D(d1), D(a), int(lust), D(.5), D(burst), SPIRIT, s)
    p = 1 - math.exp(-sum(s[2 * n + m] * HZ.rate(*((E, S) if k == 1.0 else (E20, S20)), n, bool(m)) for n in range(1, 40) for m in (0, 1))); z = "8+" if len(tg) >= 8 else "1-7"; c = P.COST[z]; w = p * P.LOST[z][0] * P.LOST[z][1]
    return sec, p, (sec + p * c[0]) / (1 - w) - sec, p * c[1] / (1 - w)
P.expect = expect; WAYS = (("before", OLDL, ("rule",)), ("now", NOWL, ("rule",)), ("now, 11", NOWL, ("rule", 11)), ("at most 11", NOWL, ("flat", 11)), ("at most 8", NOWL, ("flat", 8)))
if __name__ == "__main__":
    G.project = project; T = {}; first = collections.defaultdict(dict); byd = collections.defaultdict(dict)
    for key, db, run_, pk in SETS:
        R = G.Rec(db, run_, pk); R.key = key
        for nm, L, mode in WAYS:
            MODE = mode; rows = X.Rows(G.SPIKE, G.FROM, {**NEW["drop"], EFFIGY: 22e3, 241874: 217e3, 241911: 480e3, 250478: 422e3, 241872: 0, 241876: 611e3}); rows.learn = lambda *a, **k: None
            for o in G.replay(R, L, rows):
                lv = R.lv[o["p"]]; d = o["d"]; k = mult(lv) / mult(24); cu = curve(key, o["p"], d); byd[key, o["p"], lv, d["seq"]][nm] = o["chosen"]
                if d["seq"] == 1: first[lv, key][nm] = first[lv, key].get(nm, []) + [o["chosen"]]
                tg = [(HP.get(e, 25e6) * k, e, i * 3.0) for i, e in enumerate(o["tg"])]; s, p, x, y = expect(tg, G.bodies(R, d, o["p"]), max(9, 3.0 * len(tg)), d["d1"] / d["damage_mult"] * cu[0], cu[1], d["lust"], d["burst_ready"], k)
                v = T.setdefault((lv, nm), [0] * 6 + [collections.Counter()]); v[0] += 1; v[1] += len(tg); v[2] += s; v[3] += p; v[4] += x; v[5] += y; v[6][size(len(tg))] += 1
    print("1. all decisions with the seed rows, each level's own death rates, a death's cost as at +24; 'now, 11': the rule now under a bound of 11")
    for (lv, nm), v in sorted(T.items(), key=lambda x: x[0][0]): print(f"   +{lv} {nm:11s} {v[0]} gathers, {v[1] / v[0]:4.1f} creatures each {dict(sorted(v[6].items()))}; a creature {v[2] / v[1]:.1f} s, with the deaths' cost {(v[2] + v[4]) / v[1]:.1f} s; for 100 creatures {100 * v[3] / v[1]:.1f} gathers with a death, {100 * v[5] / v[1]:.0f} members lost")
    print("   first gathers:", {f"+{a} {b}": v for (a, b), v in sorted(first.items())})
    with open("/tmp/gw/sizes.tsv", "w") as o:
        o.write("set\ttank\tkey_level\tseq\t" + "\t".join(n for n, *_ in WAYS) + "\n"); [o.write("\t".join(map(str, k)) + "\t" + "\t".join(str(v.get(n, "")) for n, *_ in WAYS) + "\n") for k, v in byd.items()]
    # 2. the route to the end of route pull 12
    MODE = ("rule",); R = G.Rec(*SETS[0][1:]); R.key = "pr1"; dec = [(p, d) for t, p, ty, d in R.ev if ty == "capacity" and d["result"] == "decide" and R.lv.get(p) == 24 and p in R.K]
    fr = P.model(R, [d for _, d in dec if d["seq"] == 1]); la = [(p, d) for p, d in dec if d["chain"] == 21]; later = P.model(R, [d for _, d in la]); sd = st.median(d["d1"] / d["damage_mult"] for _, d in dec); fr["lust"] = True
    old = (dict(fr), dict(later)); fr.update(d1=sd * SEEDS[0], a=SEEDS[1]); later.update(d1=st.median(d["d1"] / d["damage_mult"] * curve("pr1", p, d)[0] for p, d in la), a=st.median(curve("pr1", p, d)[1] for p, d in la))
    print("2. +24, the median party; fresh", {k: round(v, 2) for k, v in fr.items()}, "| later", {k: round(v, 2) for k, v in later.items()})
    a = G.units([s for s in G.CH[12] if s in G.SP and 1 <= G.ROUTE.get(s, 99) <= 9]); b = G.units([s for s in G.CH[21] if s in G.SP and 10 <= G.ROUTE.get(s, 99) <= 12]); one = [p for k in sorted(a) for p in a[k]]; two = [p for k in sorted(b) for p in b[k]]
    pat = [p for p in one if any(G.SP[x][0] == SPIRIT for x in p)]; rest = [p for p in one if p not in pat]; alone = [([(HP[SPIRIT], SPIRIT, 0.0)], 9.0)]
    def rate(tg, m, dr, L):
        prepare(L, 1.0); c = dict(tg=tg, body=P.body(m), rows={e: (G.SEED[e][0], 0.0 if e == TENDER else G.SEED[e][1]) for e in HP}, k=1.0, draw=max(dr, 9), lust=m["lust"], burst=m["burst"], heal=m["heal"], d1=m["d1"], a=m["a"], seed=m["d1"]); return RU.ask(L, c, (1.0, m["a"]) if L.now else None)
    def split(units, m, L):
        out = []; u = list(units)
        while u:
            k = 1
            for j in range(1, len(u) + 1):
                tg, dr = P.arrive(u[:j]); r = rate(tg, m, dr, L)
                if r[0] is None or r[1] is not None: break
                k = j
            out.append(u[:k]); u = u[k:]
        return out
    def capped(units, cap):
        o = []; c = []
        for p in units:
            if c and sum(map(len, c)) + len(p) > cap: o.append(c); c = []
            c.append(p)
        return o + [c]
    def whole(plan):
        s = x = y = 0.0
        for i, (tg, dr) in enumerate(plan): m = later if i else fr; e = expect(tg, P.body(m), dr, m["d1"], m["a"], m["lust"], m["burst"]); s += e[0] + (25.0 if i else 0); x += e[2]; y += e[3]
        return f"{'+'.join(str(len(t)) for t, _ in plan):26s} {s:4.0f} s without a death, members lost {y:4.1f}, with the deaths' cost {s + x:4.0f} s"
    for nm, f1, f2 in (("the rule before", split(rest, old[0], OLDL), split(two, old[1], OLDL)), ("the rule now", split(rest, fr, NOWL), split(two, later, NOWL)), *((f"at most {c}", capped(rest, c), capped(two, c)) for c in (13, 11, 9, 8, 6)), ("everything at once", [rest], [two])):
        print(f"   {nm:18s}", whole([P.arrive(u) for u in f1] + alone + [P.arrive(u) for u in f2]))
    print("   (the Spirit of Hunger of route pull 7 fought alone in every way; 25 s of walks before every gather after the first)")

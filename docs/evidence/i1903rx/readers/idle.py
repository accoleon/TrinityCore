"""idle.py RO_READERS SIDES.pkl PICKLES TAG [KEY...]: the seconds out of combat of every key by place and cause, beside the +21 log (22980036) and the +24 log (26968381). RO_READERS: the directory
of i1903ro's readers (lib.py, mj.py, keys.py). A second is out of combat when no creature that is engaged is alive or no blow passed for 5 s (lib.py); stretches under 2 s are left out.
KEY: a key left out, whose party stood down. Cause of a second, the first that holds: a member dead or running back (corpse), no event of the party for over 3 s (host stall), the puller moves over 2 yd/s (walk), else what it stands for: an open hold order of its
prep lane (its detail), a shelter, a passage, a gate's use, a link's hop, a patrol; `other` is what none owns. The logs' seconds are walks: positions come with casts only, so no speed is read from them."""
import sys, math, bisect, pickle, collections as C
sys.path.insert(0, sys.argv[1])
import lib, mj, keys
NAMES = ["start", "first gather", "second gather", "third gather", "The Hoardmonger", "walk to the valley", "valley", "snow field", "ridge", "Sentinel of Winter", "walk to the stairs", "stairs and causeway", "Loa Speaker Nanea", "Nalorakk"]
LOGS = (("22980036", "+21 log", 114, 200, 467, 569, 735), ("26968381", "+24 log", 118, 196, 506, 637, 827)); L = lib.load(sys.argv[2])
def first(s, ents, after): return min((a for g, (a, b) in s.life.items() if s.ent[g] in ents and a > after), default=None)
def idle(s):
    out, a = [], None
    for i in range(int(s.s["end"]) + 1):
        if not s.fight[i] and a is None: a = i
        if s.fight[i] and a is not None:
            if i - a >= 2: out += range(a, i)
            a = None
    return out
def place(m, t): return NAMES[max([i for i, x in enumerate(m[:14]) if x is not None and x <= t], default=0)]
T = C.defaultdict(lambda: C.defaultdict(C.Counter)); N = {20: 0, 24: 0}; per = {}
for k, name, second, third, valley, snow, ridge in LOGS:
    s = L[k]; b = [x[1:] for x in s.s["boss"]]; m = [0, first(s, {241813, 241816, 241809}, 0), second, third, b[0][0], b[0][1], valley, snow, ridge, b[1][0], b[1][1], first(s, {245143, 245146, 245190}, b[1][1]), first(s, {244889}, b[1][1]), b[2][0]]
    for t in idle(s): T[name][place(m, t)]["walk"] += 1
for P in mj.load(sys.argv[3]):
    if P["s"] in sys.argv[5:]: continue
    s = L[sys.argv[4] + P["s"]]; o = keys.build(P); b = {x[0]: x[1:] for x in s.s["boss"]}; ev = P["ev"]; tk = next(g for g, r in P["mem"].items() if mj.role(r) == "tank"); lv = P["lv"]; N[lv] += 1
    q = lambda *r: min((x[0] for n in r for x in o["pulls"].get(n, [])), default=None); g = lambda e, i: b[e][i] if e in b else None
    m = [0, q(1, 2, 3), q(6, 7), q(8), g(241812, 0), g(241812, 1), q(10, 11, 12), q(16, 17), q(25, 26, 27), g(244100, 0), g(244100, 1), q(30, 31), first(s, {244889}, g(244100, 1) or 0) if g(244100, 1) else None, g(246404, 0)]
    pos = [(e[0], e[5], e[6]) for e in ev if e[1] == tk and e[5] is not None]; ks = [x[0] for x in pos]; al = sorted(e[0] for e in ev)
    def speed(t):
        i = bisect.bisect_right(ks, t) - 1; j = bisect.bisect_left(ks, t + 1)
        if i < 0 or j >= len(ks) or ks[j] == ks[i]: return 0
        d = math.dist(pos[i][1:], pos[j][1:]); return d / (ks[j] - ks[i]) if d < 200 else 0
    dead = [(x[1] - 0.5, x[2]) for x in s.s["dead"]] + [(e[0], e[0] + 5) for e in ev if e[3] == "order" and e[4].get("kind") == "recovery"]
    hold, op = [], {}
    for e in ev:
        d = e[4]
        if e[3] == "order" and d.get("kind") == "prep" and d.get("step") == "hold":
            if d["state"] == "issued": op[d["order_id"]] = (e[0], d["detail"])
            elif d["state"] in ("landed", "cancelled", "expired") and d["order_id"] in op:
                a, w = op.pop(d["order_id"]); hold.append((a, e[0] - (5 if d["state"] == "cancelled" else 0), "hold: " + w))
        elif e[2] == "shelter" and e[3] in ("hold", "arrive"): hold.append((e[0] - 1, e[0] + 3, "shelter"))
        elif e[2] == "passage": hold.append((e[0] - 1, e[0] + 1, "passage"))
        elif e[2] == "gate" and e[3] in ("use", "errand"): hold.append((e[0] - 2, e[0] + 1, "gate use"))
        elif e[2] == "navlink" and e[3] == "cross": hold.append((e[0] - 1, e[0] + 3, "link hop"))
        elif e[2] == "pull" and e[3] in ("patrol_wait", "patrol_pass") and d.get("result") in ("begin", "holds"): hold.append((e[0], e[0] + 1, "patrol"))
    ot = {}
    for t in idle(s):
        if m[-1] and t > m[-1] and not any(a <= t + 1 and z >= t for a, z in dead): pl = "Nalorakk"
        else: pl = place(m, t)
        i = bisect.bisect_right(al, t); near = i < len(al) and al[i] - (al[i - 1] if i else 0) > 3
        if any(a <= t + 1 and z >= t for a, z in dead): c = "corpse"
        elif near: c = "host stall"
        elif speed(t) > 2: c = "walk"
        else: c = next((w for order in ("hold: healers", "hold: countdown", "hold: pull", "hold: walk", "shelter", "passage", "gate use", "link hop", "patrol") for a, z, w in hold if w == order and a <= t + 1 and z >= t), next((w for a, z, w in hold if w.startswith("hold") and a <= t + 1 and z >= t), "other"))
        T[f"+{lv}"][pl][c] += 1; ot[t] = c
    per[P["s"]] = C.Counter(ot.values())
CS = ["walk", "hold: pull", "hold: walk", "hold: healers", "hold: countdown", "shelter", "passage", "gate use", "link hop", "patrol", "corpse", "host stall"]
rest = sorted({c for lv in ("+20", "+24") for x in T[lv].values() for c in x} - set(CS)); CS += rest
for lv, log in (("+20", "+21 log"), ("+24", "+24 log")):
    n = N[int(lv[1:])]; print(f"\n{lv}: seconds out of combat a key (mean of {n}) by place and cause\nplace | +21 log | +24 log | ours | " + " | ".join(CS))
    tot = C.Counter(); a = [0, 0]
    for p in NAMES:
        x = T[lv][p]; tot.update(x); g = [sum(T[k][p].values()) for k in ("+21 log", "+24 log")]; a = [a[0] + g[0], a[1] + g[1]]
        print(p, "|", g[0], "|", g[1], "|", f"{sum(x.values()) / n:.0f}", "|", " | ".join(f"{x[c] / n:.1f}" if x[c] else "" for c in CS))
    print("all |", a[0], "|", a[1], "|", f"{sum(tot.values()) / n:.0f}", "|", " | ".join(f"{tot[c] / n:.1f}" for c in CS))
print("\nper key: " + "; ".join(f"{k} " + ", ".join(f"{w} {c}" for w, c in v.most_common()) for k, v in per.items()))

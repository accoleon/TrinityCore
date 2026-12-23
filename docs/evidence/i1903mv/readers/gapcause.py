"""gapcause.py PICKLES s,s: each second without a fight (keys.py's classes) by what the puller waited for or walked to. Pickles of i1903mj's mj.py.
One cause a second, in this order: member dead | wind (shelter.leave hold, wind phase) | patrol | way held | gate walk, gate stand | mana | countdown | regroup | walk | other stand."""
import sys, os, math, bisect, collections as C
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903mj/readers"))
import mj, keys
def spans(ev, on, off, end):
    out, a = [], None
    for e in ev:
        if a is None and on(e): a = e[0]
        elif a is not None and off(e): out.append((a, e[0])); a = None
    if a is not None: out.append((a, end))
    return out
def parse(P):
    ev = P["ev"]; o = keys.build(P); end = o["end"]; tank = next(g for g, x in P["mem"].items() if mj.role(x) == "tank")
    k = lambda f, t, *r: lambda e: e[2] == f and e[3] == t and (not r or e[4].get("result") in r)
    S = {}
    S["wind"] = spans(ev, k("shelter", "leave", "hold"), k("shelter", "leave", "leave"), end) + spans(ev, lambda e: k("shelter", "hold")(e) and e[4].get("phase") == "wind", lambda e: k("shelter", "phase")(e) and e[4].get("phase") != "wind", end)
    S["patrol"] = spans(ev, k("pull", "patrol_wait", "begin"), lambda e: k("pull", "patrol_wait", "away", "gave_up", "taken", "timeout")(e) or k("pull", "pull", "pulling")(e), end) + spans(ev, k("pull", "patrol_pass", "holds"), lambda e: k("pull", "patrol_pass")(e) and e[4].get("result") != "holds", end)
    S["way held"] = spans(ev, lambda e: k("pull", "chain", "target")(e) and e[4].get("hold"), lambda e: e[1] == tank and e[2] == "pull" and (e[3] == "engaged" or (e[3] == "chain" and not e[4].get("hold"))), end)
    gate = spans(ev, lambda e: k("gate", "pick")(e), lambda e: k("gate", "done")(e) or k("gate", "failed")(e) or k("pull", "route_pull")(e) or k("pull", "pull", "pulling")(e), end)
    S["mana"] = spans(ev, k("pull", "healer_hold", "held"), lambda e: k("pull", "healer_hold")(e) and e[4].get("result") != "held", end)
    S["countdown"] = spans(ev, k("pull", "prepull", "started"), lambda e: k("pull", "prepull")(e) and e[4].get("result") != "started", end)
    S["regroup"] = spans(ev, k("lead", "regroup", "holding"), k("lead", "regroup", "gathered"), end)
    pos = {}
    for e in ev:
        if e[1] == tank and e[5] is not None: pos.setdefault(int(e[0]), (e[5], e[6]))
    ks = sorted(pos)
    def v(i):
        j = bisect.bisect_right(ks, i) - 1; q = bisect.bisect_right(ks, i)
        return math.dist(pos[ks[j]], pos[ks[q]]) / (ks[q] - ks[j]) if 0 <= j and q < len(ks) and ks[q] - ks[j] <= 6 else 0
    R = []
    for i, c in enumerate(o["cls"]):
        if c == "fight" or i >= end: continue
        def at(s): return any(a <= i + .5 <= b for a, b in s)
        w = v(i)
        x = "recover" if c == "recover" else next((n for n in ("wind", "patrol", "way held") if at(S[n]) and w < 2), None)
        if not x and at(gate) and not at(S["mana"]): x = "gate walk" if w > 2 else "gate stand"
        x = x or next((n for n in ("mana", "countdown", "regroup") if at(S[n]) and w < 4), None) or ("walk" if w > 2 else "stand")
        R.append((i, x, w))
    return o, R, S
ORDER = ["walk", "gate walk", "gate stand", "wind", "mana", "patrol", "way held", "countdown", "regroup", "stand", "recover"]
if __name__ == "__main__":
    T = {}
    for P in mj.load(sys.argv[1], sys.argv[2].split(",")):
        o, R, S = parse(P); T[P["s"]] = C.Counter(x for _, x, _ in R); print(P["s"], "stands and walks: start-end cause")
        i = 0; out = []
        while i < len(R):
            j = i
            while j + 1 < len(R) and R[j + 1][1] == R[i][1] and R[j + 1][0] == R[j][0] + 1: j += 1
            if j - i >= 2: out.append(f"{R[i][0]}-{R[j][0] + 1} {R[i][1]}" + (f" {sum(r[2] for r in R[i:j + 1]) / (j - i + 1):.1f} yd/s" if "walk" in R[i][1] else ""))
            i = j + 1
        print("  " + "; ".join(out))
    print("\nseconds | " + " | ".join(T)); [print(c, "|", " | ".join(str(T[s][c]) for s in T)) for c in ORDER]; print("all | " + " | ".join(str(sum(T[s].values())) for s in T))

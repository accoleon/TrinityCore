"""stands.py RO_READERS PICKLES: every walk the tank is granted out of a dying fight (`pull.leftover` walk_on) in which it stands: under 10 yd walked by the time the last creature is dead. held: the seconds of it
under an open hold of the walk or the pull whose straggler is a damage dealer within 40 yd; rider: the pack's clearing row comes over 0.5 s after the grant. to_pull: the seconds from the last death to the next pull's row."""
import sys, math, collections as C
sys.path.insert(0, sys.argv[1])
import mj
print("key | t | creatures | seconds to the last death | tank yd | why | from the last death to the next pull")
S = C.defaultdict(float)
for P in sorted(mj.load(sys.argv[2]), key=lambda p: p["s"]):
    ev = P["ev"]; tk = next(g for g, r in P["mem"].items() if mj.role(r) == "tank")
    for i, e in enumerate(ev):
        if e[3] != "leftover" or e[4].get("result") != "walk_on": continue
        end = next((x for x in ev[i + 1:] if x[3] == "leftover" and x[4].get("result") in ("dead", "fight_long", "fight_death", "joined", "no_pull")), None)
        if not end or end[4]["result"] != "dead" or end[0] - e[0] < 2: continue
        pos = [(x[5], x[6]) for x in ev[i:] if x[1] == tk and x[5] is not None and x[0] <= end[0]]
        yd = max(math.dist(pos[0], p) for p in pos)
        if yd >= 10: continue
        clear = next((x[0] for x in ev[i:] if x[3] == "pull" and x[4].get("result") == "cleared"), None)
        rg = [x for x in ev[i:] if x[0] <= end[0] and x[3] == "regroup" and x[4].get("result") in ("strung_out", "holding")]
        why = "rider" if clear and clear - e[0] > 0.5 else "regroup" if rg else "other"
        nxt = next((x[0] for x in ev[i:] if x[0] > end[0] and x[3] == "pull" and x[4].get("result") == "pulling"), None)
        S[P["s"], why] += end[0] - e[0]
        print(P["s"], "|", round(e[0]), "|", e[4].get("creatures"), "|", round(end[0] - e[0], 1), "|", round(yd), "|", why, "|", round(nxt - end[0], 1) if nxt else "")
print("seconds stood a key:", "; ".join(f"{k} {w} {v:.0f}" for (k, w), v in sorted(S.items())))
for lv in "ab": print({"a": "+20", "b": "+24"}[lv], "mean:", {w: round(sum(v for (k, x), v in S.items() if k[0] == lv and x == w) / 4, 1) for w in ("rider", "regroup", "other")})

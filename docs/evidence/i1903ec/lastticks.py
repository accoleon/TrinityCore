"""Every periodic ability of the cached fights: the interval and size of the last tick of each run of ticks.
A run: ticks of one ability, source and target with no gap above 1.6 periods. Kept: the target lives on (hit or healed 1 s
later) and at least three ticks. `short`: the last interval is under 0.95 of the period before it. `fit`: median of
(size of the short tick / size of the tick before it) / (its interval / the period), criticals halved.
Usage: lastticks.py EV.pickle [MIN_RUNS]"""
import collections, pickle, statistics as st, sys
ev = pickle.load(open(sys.argv[1], "rb")); MINR = int(sys.argv[2]) if len(sys.argv) > 2 else 8
def size(e):
    a = e.get("unmitigatedAmount") or e.get("amount", 0) + e.get("absorbed", 0) + e.get("overheal", 0) + e.get("overkill", 0)
    return a / (2 if e.get("hitType") == 2 else 1)
def runs(l):
    seen = collections.defaultdict(list); last = collections.defaultdict(int); deaths = collections.defaultdict(list)
    for e in l:
        t = (e.get("targetID"), e.get("targetInstance", 0))
        if e["type"] == "death": deaths[t].append(e["timestamp"])
        if e["type"] in ("damage", "heal"):
            last[t] = max(last[t], e["timestamp"])
            if e.get("tick"): seen[(e["type"], e["abilityGameID"], e.get("sourceID"), e.get("sourceInstance", 0)) + t].append(e)
    for k, v in seen.items():
        d = [v[0]]
        for e in v[1:]:
            if e["timestamp"] - d[-1]["timestamp"] > 15: d.append(e)
        iv = [b["timestamp"] - a["timestamp"] for a, b in zip(d, d[1:])]
        if len(iv) < 3: continue
        P0 = st.median(iv); i = 0; cur = [d[0]]
        for e, x in list(zip(d[1:], iv)) + [(None, 10 ** 9)]:
            if x > 1.6 * P0:
                if len(cur) >= 4 and last[k[-2:]] - cur[-1]["timestamp"] > 1000 and not any(0 <= t - cur[-1]["timestamp"] < P0 * 1.5 for t in deaths[k[-2:]]):
                    yield k, cur
                cur = []
            if e: cur.append(e)
if __name__ == "__main__":
    A = collections.defaultdict(lambda: collections.defaultdict(list))
    for c, l in ev.items():
        for k, r in runs(l):
            t = [e["timestamp"] for e in r]; p = t[-2] - t[-3]; p2 = t[-3] - t[-4]; x = t[-1] - t[-2]
            if p < 150 or abs(p - p2) > max(40, .04 * p): continue
            a = A[(k[0], k[1], "player" if (k[2] or 0) >= 0 and r[0].get("sourceIsFriendly", True) else "enemy")]
            a["n"].append(1); a["p"].append(p)
            sh = x / p
            if sh < .95:
                a["short"].append(sh); s0 = st.median(size(e) for e in r[-4:-1]); a["fit"].append(size(r[-1]) / s0 / sh if s0 else 0); a["raw"].append(size(r[-1]) / s0 if s0 else 0)
    print("type  ability  source runs short share% period_ms(med)  fit: median [q1 q3]  raw median")
    for k, a in sorted(A.items(), key=lambda x: -len(x[1]["n"])):
        if len(a["n"]) < MINR: continue
        f = sorted(a["fit"]); q = f"{st.median(f):.2f} [{f[len(f)//4]:.2f} {f[3*len(f)//4]:.2f}] {st.median(a['raw']):.2f}" if f else "-"
        print(f"{k[0]:6} {k[1]:8} {k[2]:6} {len(a['n']):5} {len(a['short']):5} {100*len(a['short'])/len(a['n']):5.0f}% {st.median(a['p']):7.0f}  {q}")

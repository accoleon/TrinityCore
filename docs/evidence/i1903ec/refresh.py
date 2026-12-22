"""The duration a refresh leaves, for auras that then ran out (a tick within 60 ms of the removal).
fresh: removal minus application with no refresh between. For refreshed ones: a = removal minus the last refresh, b = the same
minus the time from that refresh to its next tick; `rem` the time left at the refresh is not in the log. Rounded to 50 ms, most common first.
Usage: refresh.py EV.pickle [ability ...]"""
import bisect, collections, pickle, statistics as st, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2"); import wowdb2
ev = pickle.load(open(sys.argv[1], "rb")); only = set(map(int, sys.argv[2:]))
stack = {r.get("SpellID"): r.get("CumulativeAura") for r in wowdb2.open_table("SpellAuraOptions").records}
K = lambda e: (e["abilityGameID"], e.get("sourceID"), e.get("sourceInstance", 0), e.get("targetID"), e.get("targetInstance", 0))
S = collections.defaultdict(lambda: collections.defaultdict(list))
for c, l in ev.items():
    tk, rem, ref, app = (collections.defaultdict(set) for _ in range(4))
    for e in l:
        y = e["type"]
        if "abilityGameID" not in e: continue
        if y in ("damage", "heal") and e.get("tick"): tk[K(e)].add(e["timestamp"])
        elif y in ("removedebuff", "removebuff"): rem[K(e)].add(e["timestamp"])
        elif y in ("applydebuff", "applybuff"): app[K(e)].add(e["timestamp"])
        elif y in ("refreshdebuff", "refreshbuff", "applydebuffstack", "applybuffstack"): ref[K(e)].add(e["timestamp"])
    for k, ts in tk.items():
        if only and k[0] not in only: continue
        ts = sorted(ts)
        for r in rem[k]:
            if not any(abs(t - r) <= 60 for t in ts): continue
            A = [a for a in app[k] if a < r]
            if not A: continue
            a = max(A); R = [x for x in ref[k] if a + 20 < x < r - 20]
            if not R: S[k[0]]["fresh"].append(r - a); continue
            x = max(R); n = ts[bisect.bisect_left(ts, x - 5)]
            S[k[0]]["a"].append(r - x); S[k[0]]["b"].append(r - n)
            S[k[0]]["mod"].append(n - x)
f = lambda v: " ".join(f"{b}x{n}" for b, n in collections.Counter(round(x / 50) * 50 for x in v).most_common(6)) + (f" (sd {st.pstdev(v):.0f})" if len(v) > 1 else "")
for i, d in sorted(S.items(), key=lambda x: -len(x[1]["a"])):
    print(i, "stacks", stack.get(i, 0), "| fresh", len(d["fresh"]), f(d["fresh"]), "| refreshed", len(d["a"]), "| a", f(d["a"]), "| b", f(d["b"]))

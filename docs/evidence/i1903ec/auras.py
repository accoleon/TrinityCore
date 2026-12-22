"""Ticks against the aura rows of the same ability, source and target.
end: removal time minus the last tick, by how the aura ended (dispel, death, natural expiry = the rest); share of removals with
     a tick inside 60 ms, and of those the short ones.
refresh: phase of the first tick after a refresh. `kept`: it comes one period after the tick before the refresh;
     `restart`: one period after the refresh. Counted only where the two are 25 % of a period apart.
Usage: auras.py EV.pickle [ability ...]"""
import bisect, collections, pickle, statistics as st, sys
ev = pickle.load(open(sys.argv[1], "rb")); only = set(map(int, sys.argv[2:]))
from_ticks = lambda e: (e["abilityGameID"], e.get("sourceID"), e.get("sourceInstance", 0), e.get("targetID"), e.get("targetInstance", 0))
E = collections.defaultdict(lambda: collections.defaultdict(list)); RF = collections.defaultdict(collections.Counter)
for c, l in ev.items():
    tk = collections.defaultdict(list); rem = collections.defaultdict(list); ref = collections.defaultdict(list); app = collections.defaultdict(list)
    death = collections.defaultdict(list); disp = collections.defaultdict(list)
    for e in l:
        y = e["type"]
        if y in ("damage", "heal") and e.get("tick"): tk[from_ticks(e)].append((e["timestamp"], e))
        elif y.startswith("remove") and "stack" not in y and "abilityGameID" in e: rem[from_ticks(e)].append(e["timestamp"])
        elif y.startswith("refresh") and "abilityGameID" in e: ref[from_ticks(e)].append(e["timestamp"])
        elif y.startswith("applydebuff") or y.startswith("applybuff"):
            if "abilityGameID" in e: (ref if "stack" in y else app)[from_ticks(e)].append(e["timestamp"])
        elif y == "death": death[(e.get("targetID"), e.get("targetInstance", 0))].append(e["timestamp"])
        elif y == "dispel": disp[(e.get("extraAbilityGameID"), e.get("targetID"), e.get("targetInstance", 0))].append(e["timestamp"])
    near = lambda L, t, w: any(abs(x - t) <= w for x in L)
    for k, v in tk.items():
        if only and k[0] not in only: continue
        ts = sorted({t for t, _ in v}); ts = [t for i, t in enumerate(ts) if i == 0 or t - ts[i-1] > 15]
        if len(ts) < 4: continue
        P = st.median(b - a for a, b in zip(ts, ts[1:]))
        for r in set(rem[k]):
            i = bisect.bisect_right(ts, r + 60)
            if i < 3 or r - ts[i-1] > 1.5 * P: continue
            p = ts[i-2] - ts[i-3]
            if abs(p - P) > .25 * P: continue
            how = "death" if near(death[k[3:]], r, 300) else "dispel" if near(disp[(k[0],) + k[3:]], r, 100) else "expiry"
            E[k[0]][how].append((r - ts[i-1], (ts[i-1] - ts[i-2]) / p))
        for r in set(ref[k]):
            i = bisect.bisect_left(ts, r + 20)
            if i < 2 or i >= len(ts): continue
            p = ts[i-1] - ts[i-2]
            if abs(p - P) > .25 * P or r - ts[i-1] > p or ts[i] - r > 1.6 * P: continue
            if r - ts[i-1] < .25 * p: continue
            a, b = abs(ts[i] - ts[i-1] - p), abs(ts[i] - r - p)
            RF[k[0]]["kept" if a < .1 * p else "restart" if b < .1 * p else "other"] += 1
for i in sorted(E, key=lambda i: -sum(map(len, E[i].values()))):
    for how, x in E[i].items():
        at = [s for d, s in x if abs(d) <= 60]
        print(f"end {i:8} {how:7} n {len(x):4}  tick at removal {len(at):4} ({100*len(at)//len(x)}%), short {sum(s < .95 for s in at):4}; removal without a tick: ms since the last tick {sorted(round(d) for d, s in x if abs(d) > 60)[:12]}")
for i, c in sorted(RF.items(), key=lambda x: -sum(x[1].values())): print("refresh", i, dict(c))

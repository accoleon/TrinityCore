"""deaths_back.py PICKLEDIR KEY...: every death out of a wipe: what the corpse was told (`recovery.call`), the time to its raise or release, the way back the lane
reckoned and the time it took, and the seconds the run stood in its recovery (no pull asked for).
PICKLEDIR: one pickle per key of docs/evidence/i1903rg/readers/mj.py."""
import sys, pickle
for k in sys.argv[2:]:
    P = pickle.load(open(f"{sys.argv[1]}/{k}.pkl", "rb")); D = {}; out = []; since = None
    for e in P["ev"]:
        t, who, a, b, d = e[:5]; n = (P["mem"].get(who) or "")[:9]; q = D.get(who)
        if a == "recovery" and b == "start": since = t
        if a == "recovery" and b == "resume" and since: print(f"{k} recovery {since:.0f}-{t:.0f} {t - since:.0f} s wipe {d.get('wipe')}"); since = None
        if a == "death" and b == "died": D[who] = dict(t=t, n=n, calls=[], back=None, holds=[])
        elif q and a == "recovery" and b == "call": q["calls"].append((round(t - q["t"]), d["call"], d.get("charges"), d.get("battle_res_ready"), d.get("charge_kept"), d.get("wipe"))); q["est"] = d.get("run_back_s") if q.get("est", -1) in (-1, None) else q["est"]
        elif q and a == "controller" and b == "battle_res_hold": q["holds"].append((d["reason"], round(d["fight_left_s"])))
        elif q and a == "death" and b == "revived": q["rev"] = (round(t - q["t"]), d.get("how"))
        if q and "rev" in q and (q["back"] is None) and (q["rev"][1] != "dungeon_entrance" or (a, b) in (("recovery", "arrived"), ("recovery", "skip"))):
            q["back"] = round(t - q["t"] - q["rev"][0]); out.append(q); D.pop(who)
    for q in sorted(out + list(D.values()), key=lambda q: q["t"]):
        print(f"{k} {q['t']:.0f} {q['n']} revived {q.get('rev')} back after {q['back']} (reckoned {q.get('est') and round(q['est'])}) calls {q['calls']} holds {q['holds'][:3]}")

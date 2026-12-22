#!/usr/bin/env python3
"""party.py ARCHIVE.sqlite RUN[,RUN]: the numbers of README.md that one party run can check, for the Restoration Shamans of an unpacked bots-events archive.
Endangered = the bot's own projection in the bands of the rows for an endangered member."""
import bisect, collections, json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); runs = sys.argv[2]
heal = collections.Counter(); ns = collections.Counter(); wait = []; secs = 0
for run, g in c.execute(f"select distinct e.run_id, e.guid from event e join bot b on b.guid=e.guid where e.run_id in ({runs}) and b.class=7 and e.map=2825 and e.feature='heal'").fetchall():
    bad = []; cast = []; hw = []
    for t, f, ty, p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and map=2825 and subsystem='Combat' and feature in('heal','rotation') order by t,id", (run, g)):
        if ty not in ("done", "projection", "cast_verified", "cast_unverified"): continue
        p = json.loads(p)
        if ty == "projection":
            n, q = p["now_pct"], p["projected_pct"]; secs += p["member_guid"] == g
            if n > 0 and (q <= 0 or n <= 80 and q <= 20 or n <= 50 and q <= 35): bad.append(t)
        elif ty == "done":
            heal[p["spell"]] += p["effective"]; heal[p["spell"], "n"] += 1
            if p["spell"] == 77472: hw.append(t)
        elif p.get("spell") == 378081 and not p.get("why", "").startswith("cancel"): cast.append(t)
    for t in cast:
        i = bisect.bisect_left(bad, t - 1500); d = i < len(bad) and bad[i] <= t + 300; j = bisect.bisect_left(hw, t - 200)
        ns["casts"] += 1; ns["with a member endangered"] += d; ns["Healing Wave landed within 1.5 s"] += j < len(hw) and hw[j] <= t + 1500
    first = [t for i, t in enumerate(bad) if not i or t - bad[i - 1] > 5000]; ns["endangered moments"] += len(first)
    ns["of them with Nature's Swiftness within 2.5 s"] += sum(any(t - 1000 <= x <= t + 2500 for x in cast) for t in first)
print(dict(ns)); print("seconds in combat", secs, "; Healing Tide 114942 heals", heal[114942, "n"], "; effective healing k a second", round(sum(v for k, v in heal.items() if not isinstance(k, tuple)) / max(1, secs) / 1e3))

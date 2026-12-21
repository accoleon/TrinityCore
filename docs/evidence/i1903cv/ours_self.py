#!/usr/bin/env python3
"""Our Restoration healer over its first stand, the counterpart of ref_self.py, per party and pooled: health % readings
(min, median, share under 70/50), damage taken by spell (k/s), the self share of its heals, the projection at each heal
pick on itself and on others (now %, projected %), Healing Wave 77472 hits on itself (raw, crit) and its casts per target.
Usage: ours_self.py DB RUN SPAN_S SUFFIX..."""
import collections, json, sqlite3, statistics, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); span = float(sys.argv[3]) * 1000
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
SP = {1238439: "Razor Dive", 1: "melee"}
allh, taken, hw, picks, hwcast, readings_party = [], collections.Counter(), [], collections.defaultdict(list), collections.Counter(), {}
alive_total = 0.0
for suf in sys.argv[4:]:
    hn = "Kukokarn"[:12 - len(suf)] + suf
    h = inv.get(hn); tank = inv.get("Viadok"[:12 - len(suf)] + suf)
    st = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand'", (run, tank)).fetchone()[0]
    if not st:
        print(f"  {suf}: no stand"); continue
    td = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (run, h, st)).fetchone()[0]
    end = min(td or st + span, st + span); alive = (end - st) / 1000; alive_total += alive
    hs = []
    for (p,) in db.execute("SELECT payload FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='taken' AND t>=? AND t<=?", (run, h, st, end)):
        d = json.loads(p); hs.append(100 * d["hp"] / d["max_hp"])
        taken[d.get("source") if d["spell"] == 1 else SP.get(d["spell"], d["spell"])] += d.get("health_removed", 0) + d.get("absorbed", 0)
    for (p,) in db.execute("SELECT payload FROM event WHERE run_id=? AND guid=? AND feature='heal' AND type='done' AND t>=? AND t<=?", (run, h, st, end)):
        d = json.loads(p)
        if d.get("target") == hn:
            hs.append(d.get("target_hp_pct", 0))
            if d["spell"] == 77472:
                hw.append((d["amount"] + d.get("overheal", 0), d.get("crit")))
    for (p,) in db.execute("SELECT payload FROM event WHERE run_id=? AND guid=? AND feature='heal' AND type='cast' AND t>=? AND t<=?", (run, h, st, end)):
        d = json.loads(p)
        who = "self" if d["target"] == hn else "other"
        picks[who].append((d["now_pct"], d["projected_pct"]))
        if d["spell"] in (77472, 8004):
            hwcast[who] += 1
    allh += hs
    print(f"  {suf}: alive {alive:.0f} s{' (died)' if td and td <= st + span else ''}; health min {min(hs or [0]):.0f} median {statistics.median(hs or [0]):.0f}")
print(f"pooled {alive_total:.0f} healer-alive s")
print(f"  health %: median {statistics.median(allh):.0f}; under 70 {sum(h < 70 for h in allh) / len(allh):.2f}, under 50 {sum(h < 50 for h in allh) / len(allh):.2f} (reference median 68, 0.57, 0.19)")
print("  damage taken k/s alive: " + ", ".join(f"{k} {v / alive_total / 1000:.0f}" for k, v in taken.most_common(8)) + f"; total {sum(taken.values()) / alive_total / 1000:.0f}")
for who, l in picks.items():
    print(f"  heal picks on {who}: {len(l)}; median now {statistics.median(x[0] for x in l):.0f}% projected {statistics.median(x[1] for x in l):.0f}%")
print(f"  Healing Wave casts: self {hwcast['self']}, other {hwcast['other']} (reference 5 / 2 in 32 s)")
if hw:
    print(f"  Healing Wave on itself: {len(hw)} hits, raw median {statistics.median(a for a, _ in hw) / 1000:.0f}k, crits {sum(1 for _, c in hw if c)} (reference 5 hits, raw 459k median, 3 crits, non-crit 266-270k)")

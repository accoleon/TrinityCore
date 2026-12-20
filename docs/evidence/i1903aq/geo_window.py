"""i1903ao geo.py's tank facing read, bounded per tank: geometry snapshots with attackers in melee reach (how many behind), and
melee hits on the tank that landed (normal/crit/block/parry) while its dodge chance read >= 100, split by the last snapshot
(an attacker in reach behind or not, fresh = within 3 s). usage: geo_window.py DB RUN GUID:T_FROM:T_TO ..."""
import sqlite3, json, bisect, sys, collections
c = sqlite3.connect(sys.argv[1]); run = int(sys.argv[2])
for spec in sys.argv[3:]:
    g, a, b = map(int, spec.split(":"))
    geo = []
    for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='spacing' and type='posture' and json_extract(payload,'$.what')='geometry' and t between ? and ? order by t", (run, g, a, b)):
        at = json.loads(p)["attackers"]; geo.append((t, at.count("in reach, behind"), at.count("in reach, in front")))
    snaps = [x for x in geo if x[1] + x[2]]
    rows = collections.Counter(); landed = 0
    ts = [x[0] for x in geo]
    for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='taken' and json_extract(payload,'$.kind')='melee' and t between ? and ? order by t", (run, g, a, b)):
        d = json.loads(p)
        if d["outcome"] not in ("normal", "crit", "dodge", "parry", "block"): continue
        landed += d["outcome"] != "dodge"
        if d["dodge_pct"] < 100 or d["outcome"] == "dodge": continue
        i = bisect.bisect_right(ts, t) - 1
        key = "nogeo" if i < 0 else ("behind>0" if geo[i][1] else "behind=0") + (" fresh" if t - geo[i][0] < 3000 else " stale")
        rows[key] += 1
    beh = sum(x[1] for x in snaps); tot = sum(x[1] + x[2] for x in snaps)
    print(f"guid {g} {(b - a) / 1000:.0f} s: snapshots with an attacker in reach {len(snaps)}, with one behind {sum(1 for x in snaps if x[1])}"
          f" ({100 * sum(1 for x in snaps if x[1]) / max(1, len(snaps)):.0f} %); attackers in reach {tot}, behind {beh} ({100 * beh / max(1, tot):.0f} %)")
    print(f"  melee hits landed (not dodged) {landed}; landed with dodge_pct >= 100: {sum(rows.values())} {dict(rows)}")

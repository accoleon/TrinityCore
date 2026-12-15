#!/usr/bin/env python3
"""Per pull (telemetry encounter --ref --json): kill time against the reference band, raid damage per second against the
reference, deaths; then per side the mean spec damage per second (Twin Fangs). usage: summary.py EVIDENCE_DIR"""
import collections, glob, json, os, sys

d = sys.argv[1]
SIDES = [("before", "before"), ("afterB", "afterB"), ("afterA", "waveA"), ("after0", "wave0")]
spec = collections.defaultdict(lambda: collections.defaultdict(list))
print("side    enc  encounter         kill_s  ref_s  verdict      raid_ks  ref_ks  vs_ref  deaths")
for side, sub in SIDES:
    for f in sorted(glob.glob(os.path.join(d, sub, "pull*.json")), key=lambda p: int(p.split("pull")[-1][:-5])):
        j = json.load(open(f))
        e, r = j["encounter"], j["ref"]
        k, dd = r["kill"], r["damage_done"]
        print("%-7s %3d  %-16s %7.1f %6.1f  %-10s %8.0f %7.0f  %6.3f  %d" % (side, e["id"], e["name"][:16], k["ours_s"], k["ref_s"],
              k["verdict"], dd["ks"], dd["ref_ks"], dd["vs_ref"], len(j["deaths"])))
        if e["encounter_id"] == 3421:
            for s in r["specs"]:
                spec[s["spec"]][side].append(s["ks"])
print("\nTwin Fangs damage per second per spec (k, mean over the side's pulls)")
print("%-22s" % "spec" + "".join("%10s" % s for s, _ in SIDES) + "  afterB/before")
for s, v in sorted(spec.items()):
    m = {k: sum(x) / len(x) for k, x in v.items() if x}
    print("%-22s" % s + "".join("%10.0f" % m[k] if k in m else "%10s" % "-" for k, _ in SIDES)
          + ("  %.2f" % (m["afterB"] / m["before"]) if "afterB" in m and m.get("before") else ""))

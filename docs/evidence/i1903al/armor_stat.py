#!/usr/bin/env python3
"""The enemy's own armor stat per key level: the `armor` resource Warcraft Logs puts on a damage event whose resource
actor is the target (includeResources), for Frostfang, Thornclaw Gatherer and Nalorakk, per run (cache only)."""
import statistics
import sys
from collections import Counter

sys.path.insert(0, __file__.rsplit("/", 1)[0])
import recon  # noqa: E402

W = recon.wcllib.Wcl(recon.CACHE, offline=True)
IDS = {241874: "Frostfang", 241813: "Thornclaw Gatherer", 246404: "Nalorakk"}
print("key\treport\t" + "\t".join("%s armor (hits)" % n for n in IDS.values()))
for k, code, fight in recon.runs():
    try:
        m = recon.meta(W, code, fight)
        f = m["fights"][0]
        hits = recon.events(W, code, fight, "DamageTaken", "Enemies", resources=True, end=f["endTime"])
    except recon.wcllib.WclError:
        continue
    actors = {a["id"]: a.get("gameID") for a in m["masterData"]["actors"]}
    per = {i: Counter() for i in IDS}
    for e in hits:
        g = actors.get(e.get("targetID"))
        if g in per and e.get("resourceActor") == 2 and "armor" in e:
            per[g][e["armor"]] += 1
    print("+%d\t%s\t%s" % (k, code, "\t".join("%s (%d)" % (c.most_common(1)[0][0], sum(c.values())) if c else "-"
                                              for c in per.values())))

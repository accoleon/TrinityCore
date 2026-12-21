#!/usr/bin/env python3
"""Spirit of Hunger 245855: per creature the party killed, first damage to the killing blow (Combat.damage.done
target_entry 245855, killed true), and the share of its damage the Brewmaster dealt; parties by bot-name suffix glob.
usage: spirit_ttd.py DB RUN GLOB"""
import fnmatch, json, sqlite3, sys
from collections import defaultdict
db, run, glob = sys.argv[1], int(sys.argv[2]), sys.argv[3]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = dict(c.execute("select guid, name from bot"))
first, killed, dmg, brew = {}, {}, defaultdict(float), defaultdict(float)
for g, t, p in c.execute("select guid, t, payload from event where run_id=? and subsystem='Combat' and feature='damage' and type='done' "
                         "and payload like '%\"target_entry\":245855%'", (run,)):
    n = names.get(g, "")
    if not fnmatch.fnmatch(n, glob):
        continue
    j = json.loads(p)
    k = (n[-2:], j["target_guid"])
    first.setdefault(k, t)
    dmg[k] += j.get("amount") or 0
    if n.startswith("Viadok"):
        brew[k] += j.get("amount") or 0
    if j.get("killed"):
        killed[k] = t
ttd = sorted((killed[k] - first[k]) / 1000 for k in killed)
share = sorted(brew[k] / dmg[k] for k in killed if dmg[k])
print(f"spirits damaged {len(first)}, killed {len(killed)}; time to die median {ttd[len(ttd)//2] if ttd else 0:.1f} s; "
      f"Brewmaster share median {share[len(share)//2] if share else 0:.2f}")

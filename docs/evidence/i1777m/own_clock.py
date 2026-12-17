#!/usr/bin/env python3
"""Pull 8 (and any pull) recounted from the first hit of the pack holding each pair (den_ref.py --json rows): a pair late on
the pull's clock that dies inside 1.33 x its scaled reference death + 1 s measured from its own pack's first hit is late only
because an earlier pack of the same reference pull started the clock. Usage: own_clock.py <den_ref.json> [pull ...]"""
import json, sys
j = json.load(open(sys.argv[1]))
pulls = {int(p) for p in sys.argv[2:]}
for r in j["rows"]:
    if pulls and r["pull"] not in pulls:
        continue
    late = [a for a in r["alive"] if a["late"]]
    own = [a for a in r["alive"] if a["ours"] - a["pack_start"] > 1.33 * a["ref_s"] + 1.0]
    print(f"pull {r['pull']:2d} party {r['party']}: pack offsets {sorted({round(a['pack_start'], 1) for a in r['alive']})}, "
          f"late on the pull clock {len(late)}, late from the own pack's first hit {len(own)} "
          + ", ".join(f"{a['spawn']} {a['ours'] - a['pack_start']:.1f}>{1.33 * a['ref_s'] + 1:.1f}" for a in own))

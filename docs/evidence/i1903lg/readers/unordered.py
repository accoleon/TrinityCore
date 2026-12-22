#!/usr/bin/env python3
"""The casts of a kick_orders.py --json file that went off without a kick: one line each with the reach and state of every member.

usage: unordered.py CASTS.json [--spell ID] [--all]
"""
import argparse, collections, json
ap = argparse.ArgumentParser(); ap.add_argument("json"); ap.add_argument("--spell", type=int); ap.add_argument("--all", action="store_true")
a = ap.parse_args()
for c in sorted(json.load(open(a.json)), key=lambda c: c["t"]):
    if c["end"] != "finished" or (a.spell and c["spell"] != a.spell) or (c["orders"] and not a.all): continue
    o = "; ".join(f"{q['bot']}{'(p)' if q['predicted'] else ''} " + " ".join(f"{t}:{s}{'/'+r if r else ''}" for t, s, r in q["states"]) for q in sorted(c["orders"], key=lambda q: q["id"]))
    print(c["t"], f"i{c['inst']}", c["caster"], c["spell"], f"{c['ms']}ms", f"rank {c['rank']}", f"{(c.get('dmg') or 0)/1e6:.2f}M", f"killed {len(c.get('killed') or [])}",
          f"near {c['nearest']} {c['nearest_yd'] or 0:.0f}", "| un", c["un"], "| stop", c["stop"], "|", o)

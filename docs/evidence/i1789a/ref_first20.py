#!/usr/bin/env python3
"""The reference kill's raid damage in the first N seconds (default 20) from `wcl-ref events ENC --type damage --json`
over every damage ability of the reference's players: usage ref_first20.py <events.json> [seconds]."""
import json
import sys

d = json.load(open(sys.argv[1]))
window = float(sys.argv[2]) if len(sys.argv) > 2 else 20.0
for kill in d["kills"]:
    total = sum(e.get("amount", 0) + e.get("absorbed", 0) for e in kill["events"] if e["type"] == "damage" and e["t_s"] < window)
    first = min((e["t_s"] for e in kill["events"] if e["type"] == "damage"), default=None)
    print(f"{d['encounter']} {kill['report']}#{kill['fight']} duration {kill['duration_s']:.1f} s: damage in the first {window:.0f} s"
          f" {total / 1e6:.1f}M (first hit at {first:.2f} s, {sum(1 for e in kill['events'] if e['t_s'] < window)} hits)")

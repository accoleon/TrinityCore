#!/usr/bin/env python3
"""One table per side from the sides' gcd-windows.json (gcd_windows.py --json).

Usage: summary.py <side>=<gcd-windows.json> [...]
Per side: raid_cooldown windows with 0 / 1 / 2+ group cooldowns, windows with none while a member had one ready, the
lowest member health per window (by the window's place in the pull: 1st, 2nd, 3rd), group cooldowns outside any
window (any window, and raid_cooldown windows only), deaths, kill durations, and the order states.
"""
import json
import statistics
import sys
from collections import defaultdict


def side(path):
    data = json.load(open(path))
    pulls = data["pulls"]
    out = defaultdict(int)
    by_place = defaultdict(list)
    for p in pulls:
        raid = [w for w in p["windows"] if w["kind"] == "raid_cooldown"]
        for i, w in enumerate(raid):
            n = len(w["casts"])
            out["windows"] += 1
            out[f"n{min(n, 2)}"] += 1
            if n == 0 and w["ready"]:
                out["none_while_ready"] += 1
            if w["lowest_pct"] is not None:
                by_place[i + 1].append(w["lowest_pct"])
        out["outside"] += len(p["outside"])
        out["outside_raid"] += sum(1 for t in p["trace"] if not any(
            w["kind"] == "raid_cooldown" and w["start"] / 1000 - 0.05 <= t["t"] <= w["end"] / 1000 + 0.05 for w in p["windows"]))
        out["deaths"] += p["deaths"]
        out["kills"] += p["result"] == "kill"
        for k, v in p["orders"].items():
            out[f"order {k}"] += v
    durations = [p["duration_s"] for p in pulls]
    return out, by_place, durations, pulls


def main():
    for arg in sys.argv[1:]:
        name, path = arg.split("=", 1)
        out, by_place, durations, pulls = side(path)
        print(f"## {name} ({pulls[0]['window_source']} windows; encounters {', '.join(str(p['encounter']) for p in pulls)})")
        print(f"raid_cooldown windows {out['windows']}: 0 -> {out['n0']}, 1 -> {out['n1']}, 2+ -> {out['n2']}; "
              f"none while one was ready {out['none_while_ready']}")
        for place in sorted(by_place):
            vals = by_place[place]
            print(f"  window {place}: lowest member hp % per pull {vals} (min {min(vals)}, median {statistics.median(vals)})")
        print(f"group cooldowns outside any window (raid, group-deadly or hp70) {out['outside']}, outside a raid_cooldown window {out['outside_raid']}; kills {out['kills']}/{len(pulls)}; deaths {out['deaths']}; "
              f"kill s {durations} (median {statistics.median(durations)})")
        orders = {k[6:]: v for k, v in out.items() if k.startswith("order ")}
        print(f"orders {json.dumps(orders, sort_keys=True)}")
        print()


if __name__ == "__main__":
    main()

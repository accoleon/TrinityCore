#!/usr/bin/env python3
"""Creatures other than the boss that hit the party in a boss window: first and last hit, seconds from the pull, by unit. ref_adds.py sent|nal [LO HI]"""
import sys
from ref_lib import load
boss = sys.argv[1]; lo, hi = (int(sys.argv[2]), int(sys.argv[3])) if len(sys.argv) > 3 else (2, 25)
OWN = {"Sentinel of Winter", "Fractured Shivercore", "Raging Squall", "Nalorakk", "Echo of Nalorakk", "Zul'jarra", "Environment"}
for lvl, t0, spec, names, k, d in load(boss, lo, hi):
    u = {}
    for e in k["taken"]:
        n = names.get(e.get("sourceID"), "?")
        if e["targetID"] in spec and n not in OWN and e.get("sourceID") not in spec and "Totem" not in n:
            u.setdefault((n, e.get("sourceInstance", 1)), []).append((e["timestamp"] - t0) / 1000)
    end = (max(e["timestamp"] for e in k["taken"]) - t0) / 1000
    print(f"+{lvl} fight {end:.0f} s:", "; ".join(f"{n}.{i} {min(v):.0f}..{max(v):.0f}" for (n, i), v in sorted(u.items(), key=lambda x: min(x[1])) if len(v) > 2) or "none")

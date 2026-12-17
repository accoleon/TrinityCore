#!/usr/bin/env python3
"""Poison Bolt 1290147 (Venomfang Seer, trash) applications and the Cleanse 4987 / Nature's Cure 88423 casts that removed
nothing, per window of a stack's bots-events.sqlite (trash included, not only boss pulls).

usage: poison_bolt.py <bots-events.sqlite> <label>=<since_ms>:<until_ms> ...
"""
import json
import sqlite3
import sys
from collections import Counter

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for arg in sys.argv[2:]:
    label, span = arg.split("=")
    lo, hi = (int(x) for x in span.split(":"))
    apps = Counter()
    nothing = Counter()
    for typ, p in db.execute("select type, payload from event where subsystem='Combat' and feature='dispel' and t between ? and ?", (lo, hi)):
        d = json.loads(p)
        if typ == "applied" and d["aura"] == 1290147:
            apps[d["target"]] += 1
        elif typ == "cast" and d["spell"] in (4987, 88423) and d["result"] == "nothing":
            nothing[d["target"]] += 1
    print(f"{label}: Poison Bolt applications {sum(apps.values())} {dict(apps)}; Cleanse/Nature's Cure casts that removed nothing "
          f"{sum(nothing.values())} {dict(nothing)}")

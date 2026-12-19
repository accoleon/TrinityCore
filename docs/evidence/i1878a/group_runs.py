#!/usr/bin/env python3
"""Group encounter JSONs by Den party (the bot-name suffix) and print the `label=json,json,json` args of rotation_runs.py.

usage: group_runs.py <side> <json> [<json> ...]
"""
import json, sys
BASE = ("Vorgufen", "Baehelk", "Flodim", "Brachorhou", "Kriadrar")
side, groups = sys.argv[1], {}
for path in sys.argv[2:]:
    d = json.load(open(path))
    for p in d["damage"]:
        for b in BASE:
            if p["player"].startswith(b):
                groups.setdefault(p["player"][len(b):], set()).add(path)
                break
for suffix, paths in sorted(groups.items()):
    print(f"{side}-{suffix}={','.join(sorted(paths))}")

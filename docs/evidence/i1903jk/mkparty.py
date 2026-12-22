#!/usr/bin/env python3
"""mkparty.py den-key24.stage OUT.stage SUFFIXES SPOTS.json: one party of the five builds per suffix letter, each on its own spot."""
import json, re, sys
src, spots = open(sys.argv[1]).read(), json.load(open(sys.argv[4]))
body = src[src.index("\nbot ") + 1:src.index("\nparty ")]
blocks = re.split(r"\n(?=bot )", body)
res = ["defaults", "  goal none", ""]
for i, s in enumerate(sys.argv[3]):
    x, y, z = spots[i * 2]
    names = []
    for b in blocks:
        name = b.split()[1]
        names.append(name + s)
        lines = [l for l in b.replace(name, name + s).rstrip().split("\n") if "keystone" not in l]
        res += [lines[0], f"  at 1 {x} {y} {z + 0.5}"] + lines[1:] + [""]
    res += ["party " + ",".join(names), ""]
open(sys.argv[2], "w").write("\n".join(res) + "\n")

#!/usr/bin/env python3
"""Drops from a zone's creature file each spawn that another file's spawn of the same creature already covers: within 25 yd, or
anywhere on the map for a creature the other file places once and this file once.  usage: beside.py <zone sql> <other sql>"""
import collections, math, re, sys
def spawns(path):
    cols = None
    for i, line in enumerate(open(path).read().split("\n")):
        if line.startswith("INSERT INTO `creature` "):
            cols = re.findall(r"`(\w+)`", line)[1:]
        elif cols and line.startswith("("):
            v = dict(zip(cols, re.findall(r"'[^']*'|[^,()\s]+", line)))
            yield i, v["id"], v["map"], float(v["position_x"]), float(v["position_y"])
        else:
            cols = None
mine, other = list(spawns(sys.argv[1])), list(spawns(sys.argv[2]))
count = lambda rows: collections.Counter(r[1:3] for r in rows)
a, b = count(mine), count(other)
drop = {m[0] for m in mine if (a[m[1:3]] == 1 and b[m[1:3]] == 1)
        or any(m[1:3] == o[1:3] and math.dist(m[3:], o[3:]) < 25 for o in other)}
out = []
for i, line in enumerate(open(sys.argv[1]).read().split("\n")):
    if i in drop:
        if line.endswith(";"):
            out[-1] = out[-1].rstrip(",") + ";"
        continue
    out.append(line)
open(sys.argv[1], "w").write("\n".join(out))
print(sys.argv[1].split("/")[-1], "spawns", len(mine), "dropped", len(drop))

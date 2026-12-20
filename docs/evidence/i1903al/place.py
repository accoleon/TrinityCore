#!/usr/bin/env python3
"""Exact retail spawn points from first hits, matched to our spawns: the UPDATE drafts and the gaps.

  place.py UNITS.json OUR_CREATURE.tsv [--guids LO-HI[,LO-HI]] [--min-runs N] [--max-spread YD] [--max-move YD]

A unit's first own position, taken at its first damage taken (at most 1 s after its first combat event), is where it
stood before the pull moved it. The same creature id seen at the same point (within 3 yd) in N runs, with a median
spread of at most --max-spread, is a retail spawn point. Points are matched one to one to our spawns of that id in the
guid ranges (cheapest total distance, at most --max-move yd). Prints: matched pairs (move when over 2 yd), points with
no spawn (missing), spawns with no point (unseen).
"""
import itertools
import json
import math
import statistics
import sys
from collections import defaultdict


def arg(name, default):
    for a in sys.argv:
        if a.startswith(name + "="):
            return type(default)(a.split("=", 1)[1])
    return default


def clusters(points, eps):
    left = list(range(len(points)))
    out = []
    while left:
        seed = left.pop(0)
        group, frontier = [seed], [seed]
        while frontier:
            i = frontier.pop()
            near = [j for j in left if math.dist(points[i][:2], points[j][:2]) <= eps]
            for j in near:
                left.remove(j)
            group += near
            frontier += near
        out.append([points[i] for i in group])
    return out


def assign(points, spawns, max_move):
    """Greedy by distance (exact enough for small sets): pairs within max_move."""
    pairs = sorted((math.dist(p["xy"], (float(s["x"]), float(s["y"]))), i, j)
                   for i, p in enumerate(points) for j, s in enumerate(spawns))
    used_p, used_s, out = set(), set(), []
    for d, i, j in pairs:
        if d > max_move or i in used_p or j in used_s:
            continue
        used_p.add(i)
        used_s.add(j)
        out.append((points[i], spawns[j], d))
    return out, [p for i, p in enumerate(points) if i not in used_p], [s for j, s in enumerate(spawns) if j not in used_s]


def main():
    units = json.load(open(sys.argv[1]))
    lines = open(sys.argv[2]).read().splitlines()
    hdr = lines[0].split("\t")
    ranges = [tuple(int(x) for x in r.split("-")) for r in arg("--guids", "0-99999999").split(",")]
    min_runs, max_spread, max_move = arg("--min-runs", 4), arg("--max-spread", 1.5), arg("--max-move", 45.0)
    ours = defaultdict(list)
    for l in lines[1:]:
        r = dict(zip(hdr, l.split("\t")))
        if any(lo <= int(r["guid"]) <= hi for lo, hi in ranges):
            ours[int(r["id"])].append(r)
    per, names = defaultdict(list), {}
    for run in units:
        for u in run["units"].values():
            names[u["id"]] = u["name"]
            if u["pos"] and u["pos_dt"] is not None and u["pos_dt"] <= 1.0:
                per[u["id"]].append((u["pos"][0], u["pos"][1], run["code"]))
    print("runs %d keys %s" % (len(units), sorted({r["key"] for r in units})))
    print("kind\tid\tname\tretail x,y\truns\tspread\tour guid\tour x,y\tdist")
    for cid in sorted(ours):
        pts = []
        for g in clusters(per.get(cid, []), 3.0):
            runs = {p[2] for p in g}
            mx, my = statistics.median(p[0] for p in g), statistics.median(p[1] for p in g)
            spread = statistics.median(math.dist((mx, my), p[:2]) for p in g)
            if len(runs) >= min_runs and spread <= max_spread:
                pts.append({"xy": (mx, my), "runs": len(runs), "spread": spread})
        pairs, missing, unseen = assign(pts, ours[cid], max_move)
        for p, s, d in sorted(pairs, key=lambda x: -x[2]):
            print("%s\t%d\t%s\t%.1f,%.1f\t%d\t%.1f\t%s\t%s,%s\t%.1f" % ("move" if d > 2 else "ok", cid, names.get(cid, ""),
                  p["xy"][0], p["xy"][1], p["runs"], p["spread"], s["guid"], s["x"], s["y"], d))
        for p in missing:
            print("missing\t%d\t%s\t%.1f,%.1f\t%d\t%.1f\t-\t-\t-" % (cid, names.get(cid, ""), p["xy"][0], p["xy"][1],
                                                                  p["runs"], p["spread"]))
        for s in unseen:
            print("unseen\t%d\t%s\t-\t-\t-\t%s\t%s,%s\t-" % (cid, s["name"], s["guid"], s["x"], s["y"]))


if __name__ == "__main__":
    main()

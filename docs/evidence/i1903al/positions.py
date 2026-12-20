#!/usr/bin/env python3
"""Per creature id: retail first-seen position clusters pooled over runs vs our creature rows on map 2825.

  positions.py UNITS.json OUR_CREATURE.tsv [--max-dt S] [--eps YD] [--ids a,b]

A unit's position is its first event that carries its own coordinates (a cast it made, a debuff put on it), kept when
that event is within --max-dt seconds of the unit's first combat event (before the pull moves it far). Points are
clustered per id (single linkage, --eps); a cluster seen in fewer than 3 runs is listed as sparse. Each cluster is
matched to the nearest unmatched spawn of the same id.
"""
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


def main():
    units = json.load(open(sys.argv[1]))
    ours = defaultdict(list)
    lines = open(sys.argv[2]).read().splitlines()
    hdr = lines[0].split("\t")
    for l in lines[1:]:
        r = dict(zip(hdr, l.split("\t")))
        ours[int(r["id"])].append(r)
    max_dt, eps = arg("--max-dt", 3.0), arg("--eps", 7.0)
    only = {int(x) for x in arg("--ids", "").split(",") if x}
    per = defaultdict(list)
    names = {}
    nruns = len(units)
    for run in units:
        for k, u in run["units"].items():
            names[u["id"]] = u["name"]
            if u["pos"] and u["pos_dt"] is not None and u["pos_dt"] <= max_dt:
                per[u["id"]].append((u["pos"][0], u["pos"][1], run["code"], run["key"], u["first"]))
    print("runs: %d (keys %s)" % (nruns, sorted({r["key"] for r in units})))
    print("id\tname\tcluster x,y\tspread yd\tunits\truns\tper-run\tour guid\tour x,y\tdist yd\tverdict")
    for cid in sorted(per, key=lambda c: names[c]):
        if only and cid not in only:
            continue
        cl = sorted(clusters(per[cid], eps), key=lambda g: -len(g))
        free = list(ours.get(cid, []))
        for g in cl:
            runs = {p[2] for p in g}
            mx = statistics.median(p[0] for p in g)
            my = statistics.median(p[1] for p in g)
            spread = statistics.median(math.dist((mx, my), p[:2]) for p in g)
            best, bd = None, None
            for r in free:
                d = math.dist((mx, my), (float(r["x"]), float(r["y"])))
                if bd is None or d < bd:
                    best, bd = r, d
            if len(runs) < 3:
                verdict = "sparse"
            elif best is None or bd > 25:
                verdict = "MISSING"
            elif bd > 5:
                verdict = "misplaced"
            else:
                verdict = "ok"
            if best is not None and verdict != "sparse" and bd <= 25:
                free.remove(best)
            print("%d\t%s\t%.1f,%.1f\t%.1f\t%d\t%d\t%.2f\t%s\t%s\t%s\t%s" % (
                cid, names[cid], mx, my, spread, len(g), len(runs), len(g) / max(1, len(runs)),
                best["guid"] if best is not None and bd <= 25 else "-",
                "%s,%s" % (best["x"], best["y"]) if best is not None and bd <= 25 else "-",
                "%.1f" % bd if bd is not None else "-", verdict))
        for r in free:
            print("%d\t%s\t-\t-\t-\t-\t-\t%s\t%s,%s\t-\tunseen" % (cid, names[cid], r["guid"], r["x"], r["y"]))


if __name__ == "__main__":
    main()

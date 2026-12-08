# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.1,<9", "plumbum>=2.0,<3", "numpy>=2,<3", "websockets>=13,<17"]
# ///
"""Hostile spawns within R yd (2D) of a point: our DB before and after the removal, and LoreWalker (same entries)."""
import sys, csv, math; sys.path.insert(0, "/tmp/i1591"); from load import *
spawns, floors, pts, kind, areas = load(sys.argv[1])
rm = set(map(int, open("del.txt").read().split()))
lw = list(csv.DictReader(open("lw.tsv"), delimiter="\t"))
for c in sys.argv[2:]:
    x, y, R = map(float, c.split(","))
    H = [s for s in spawns if kind(s["id"]) == "hostile" and math.hypot(s["x"] - x, s["y"] - y) <= R]
    hid = {s["id"] for s in spawns if kind(s["id"]) == "hostile"}
    L = [r for r in lw if int(r["id"]) in hid and math.hypot(float(r["position_x"]) - x, float(r["position_y"]) - y) <= R]
    print("(%g, %g) r=%g: before %d, removed %d, after %d, LoreWalker %d" % (x, y, R, len(H), sum(s["guid"] in rm for s in H), sum(s["guid"] not in rm for s in H), len(L)))

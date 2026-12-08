# /// script
# requires-python = ">=3.12"
# dependencies = ["numpy>=2,<3"]
# ///
"""For each removed pack spawn: same-entry spawns within R yd in LoreWalker vs in our DB after the removal."""
import csv, sys, collections, numpy as np
R = float(sys.argv[1]) if len(sys.argv) > 1 else 40
lw = collections.defaultdict(list)
for r in csv.DictReader(open("lw.tsv"), delimiter="\t"): lw[int(r["id"])].append((float(r["position_x"]), float(r["position_y"])))
rm = set(map(int, open("del.txt").read().split()))
ours = collections.defaultdict(list)
for r in csv.DictReader(open("spawns.raw"), delimiter="\t"):
    if int(r["guid"]) not in rm: ours[int(r["id"])].append((float(r["position_x"]), float(r["position_y"])))
lw = {k: np.array(v) for k, v in lw.items()}; ours = {k: np.array(v) for k, v in ours.items()}
diff = collections.Counter(); bad = []
for r in csv.DictReader(open("removed.tsv"), delimiter="\t"):
    cid, x, y = int(r["id"]), float(r["x"]), float(r["y"])
    n_lw = int(np.sum(np.hypot(lw[cid][:, 0] - x, lw[cid][:, 1] - y) <= R)) if cid in lw else 0
    n_us = int(np.sum(np.hypot(ours[cid][:, 0] - x, ours[cid][:, 1] - y) <= R)) if cid in ours else 0
    diff[n_us - n_lw] += 1
    if n_us < n_lw: bad.append((r["guid"], r["name"], n_us, n_lw))
print("after-removal minus LoreWalker, same entry within %g yd of each removed spawn:" % R, sorted(diff.items()))
print("below LoreWalker:", len(bad)); [print(*b) for b in bad[:40]]

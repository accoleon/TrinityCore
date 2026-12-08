# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.1,<9", "plumbum>=2.0,<3", "numpy>=2,<3", "websockets>=13,<17", "scipy>=1.13"]
# ///
"""Per hostile entry on map 2444 with both own and pack spawns: match the kept spawns (guid outside the pack range)
to the entry's Wowhead retail points one-to-one (min-cost, 2D, cap CAP yd), then the pack spawns to the points
left. A pack spawn left unmatched while a retail point within CAP yd of it is held by a kept spawn is a duplicate.
Writes removed.tsv, entries.tsv, zones.tsv and del.txt into the working directory."""
import sys, collections, math; sys.path.insert(0, "/tmp/i1591"); from load import *
from scipy.optimize import linear_sum_assignment
J = sys.argv[1]; CAP = float(sys.argv[2]) if len(sys.argv) > 2 else 40.0
spawns, floors, pts, kind, areas = load(J)
BIG = 1e6
def match(S, W, free):
    """min-cost one-to-one of spawns S to points W[free] under CAP; returns {spawn index: point index}."""
    fi = [j for j in range(len(W)) if free[j]]
    if not S or not fi: return {}
    C = np.full((len(S), len(fi)), BIG)
    for a, s in enumerate(S):
        d = np.hypot(W[fi, 0] - s["x"], W[fi, 1] - s["y"])
        C[a] = np.where(d <= CAP, d, BIG)
    r, c = linear_sum_assignment(C)
    return {a: fi[b] for a, b in zip(r, c) if C[a, b] < BIG}
by = collections.defaultdict(list)
for s in spawns:
    if kind(s["id"]) == "hostile": by[s["id"]].append(s)
removed = []; ent = []; stats = collections.Counter()
for cid, L in sorted(by.items()):
    K = [s for s in L if not (LO <= s["guid"] <= HI)]; P = [s for s in L if LO <= s["guid"] <= HI]
    if not K or not P: continue
    W = pts.get(cid) if cid in floors else None
    if W is None: stats["entries_no_wowhead"] += 1; continue
    free = np.ones(len(W), bool)
    mk = match(K, W, free)
    for j in mk.values(): free[j] = False
    held_by_kept = ~free
    mp = match(P, W, free)
    rm = []
    for a, s in enumerate(P):
        if a in mp: continue
        d = np.hypot(W[:, 0] - s["x"], W[:, 1] - s["y"])
        if np.any((d <= CAP) & held_by_kept):
            nk = min(math.hypot(k["x"] - s["x"], k["y"] - s["y"]) for k in K)
            rm.append(s); removed.append((s, float(d.min()), nk))
    stats["entries_matched"] += 1
    ent.append((cid, L[0]["name"], len(K), len(P), len(W), len(mk), len(mp), len(rm)))
with open("removed.tsv", "w") as f:
    f.write("guid\tid\tname\tzone\tzone_name\tx\ty\tz\tnearest_wowhead_yd\tnearest_kept_same_id_yd\n")
    for s, dw, nk in sorted(removed, key=lambda r: r[0]["guid"]):
        f.write("%d\t%d\t%s\t%d\t%s\t%.1f\t%.1f\t%.1f\t%.1f\t%.1f\n" % (s["guid"], s["id"], s["name"], s["zone"], areas.get(s["zone"], ""), s["x"], s["y"], s["z"], dw, nk))
with open("entries.tsv", "w") as f:
    f.write("id\tname\tkept_spawns\tpack_spawns\twowhead_points\tkept_matched\tpack_matched\tpack_removed\n")
    for e in sorted(ent, key=lambda e: -e[-1]): f.write("\t".join(map(str, e)) + "\n")
z = collections.Counter(areas.get(s["zone"], str(s["zone"])) for s, _, _ in removed)
with open("zones.tsv", "w") as f:
    f.write("zone\tpack_removed\n")
    for k, v in z.most_common(): f.write("%s\t%d\n" % (k, v))
open("del.txt", "w").write("\n".join(str(s["guid"]) for s, _, _ in sorted(removed, key=lambda r: r[0]["guid"])))
print(dict(stats), "removed", len(removed)); print(z.most_common())
nk = sorted(r[2] for r in removed); print("nearest kept same-id yd: median %.1f p90 %.1f max %.1f" % (nk[len(nk)//2], nk[int(len(nk)*.9)], nk[-1]))

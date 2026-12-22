"""t1.py WORKDIR: damage taken per 5 s, by member and ability, the parties' median beside the reference; health of the pack left."""
import sys
from common import *
W = sys.argv[1]; R = cached(W + "/ref.pkl", reference); O = cached(W + "/ih8.pkl", lambda: load(W + "/ih.sqlite", 8, ["ua", "ub", "uc", "ud", "ue", "uf"], first=96))
AB = R["abil"]
N = {0: "melee", 1: "melee"}
nm = lambda s: N.get(s) or AB.get(s) or str(s)
bins = [(-10, 0)] + [(a, a + 5) for a in range(0, 85, 5)]
def end(P): return min([1e9] + P.get("wipe", []) + [t for t, *_ in P.get("deaths", []) if t > 20])
print("each party's analysis ends at its first death after +20:", {k: round(end(v), 1) for k, v in O.items()})
print("median max health ours", {m: med([x[8] for P in O.values() for x in P["taken"] if x[1] == m]) for m in ORDER}, "ref", R["maxhp"])
def table(title, sel, val):
    print("\n" + title + " (reference / ours median of the parties still whole), M a 5 s bin"); print(" ".join(f"{a:>9}" for a, b in bins))
    row = []
    for a, b in bins:
        k = 5 / (b - a); rv = sum(val(x) for x in R["taken"] if a <= x[0] < b and sel(x)) * k
        ov = [sum(val(x) for x in P["taken"] if a <= x[0] < b and sel(x)) * k for P in O.values() if end(P) >= b]
        row.append(f"{rv/1e6:4.1f}/" + (f"{med(ov)/1e6:4.1f}" if ov else "   -"))
    print(" ".join(row))
rem = lambda x: x[3]; full = lambda x: x[3] + x[4]
oth = lambda x: x[1] != "tank"
table("four others: health removed + absorbed", oth, full)
ids = C.Counter()
for P in [R] + list(O.values()):
    for x in P["taken"]:
        if oth(x) and -10 <= x[0] < 85: ids[nm(x[2])] += full(x)
for a, _ in ids.most_common(8): table("others: " + a, lambda x: oth(x) and nm(x[2]) == a, full)
for m in ORDER[1:]: table(m, lambda x: x[1] == m, full)
table("tank, health removed", lambda x: x[1] == "tank", rem); table("tank, removed + absorbed, creatures only", lambda x: x[1] == "tank" and x[6], full); table("tank unmitigated melee", lambda x: x[1] == "tank" and nm(x[2]) == "melee", lambda x: x[9])
ids = C.Counter()
for P in [R] + list(O.values()):
    for x in P["taken"]:
        if x[1] == "tank" and 0 <= x[0] < 60: ids[nm(x[2])] += full(x)
for a, _ in ids.most_common(8): table("tank: " + a, lambda x: x[1] == "tank" and nm(x[2]) == a, full)

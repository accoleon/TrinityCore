#!/usr/bin/env python3
"""match.py UNITS.json SPAWNS.tsv GUIDE [ROUTE]: each creature of the reference (own spawns, no summons) beside our spawn of its entry (nearest free one
first over all pairs), the distance, and that spawn's pull on the guide's keystone route. A creature with no free spawn within 60 yd is named."""
import sys, json, csv, math, re
U = json.load(open(sys.argv[1])); S = [s for s in csv.DictReader(open(sys.argv[2]), delimiter="\t") if set(s["diff"].split(",")) & {"8"}]
SUMMON = {245567, 248666, 246591, 244759, 272074, 246409, 0}; BOSS = {241812, 244100, 246404}; ALIAS = {241816: (241816, 245752)}
W = {241869: 28, 241814: 7, 241872: 9, 241874: 5, 241876: 7, 245146: 25, 241816: 7, 245752: 7, 244889: 35, 245190: 5, 245143: 5, 245855: 25, 245139: 7, 241911: 7, 241808: 8, 250478: 50, 241813: 5, 245145: 6}
route = {}
for l in open(sys.argv[3]):
    if m := re.match(r"route keystone (\d+) spawn ([\d,]+)", l):
        for sp in m[2].split(","): route[int(sp)] = int(m[1])
def pair(units):
    c = []
    for i, u in enumerate(units):
        if not u["pos"]: continue
        x, y = u["pos"][0][1:]
        for j, s in enumerate(S):
            if int(s["entry"]) in ALIAS.get(u["entry"], (u["entry"],)):
                d = math.hypot(float(s["x"]) - x, float(s["y"]) - y)
                if d <= 60: c.append((d, i, j))
    c.sort(); a, b = {}, set()
    for d, i, j in c:
        if i not in a and j not in b: a[i] = (j, d); b.add(j)
    return a, b
units = [u for u in U if not u["owner"] and u["entry"] not in SUMMON and u["entry"] not in BOSS and u["entry"] != 245148]
if __name__ == "__main__":
    a, b = pair(units); tot = 0
    for i, u in enumerate(units):
        f = W.get(u["entry"], 0); tot += f
        s = S[a[i][0]] if i in a else None
        p = u["pos"][0]
        print(f'{u["first"]:7.1f} {u["death"] or 0:7.1f} {u["entry"]} {u["name"]:24s} log ({p[1]:7.1f},{p[2]:8.1f})', f'spawn {s["guid"]} ({s["x"]},{s["y"]}) {a[i][1]:4.1f} yd grp {s["leader"]} mv {s["move"]} old route {route.get(int(s["guid"]), "-")}' if s else "NO SPAWN", "forces", f, tot)
    used = {S[j]["guid"] for j in b}
    print("\nour hostile spawns the reference leaves out:")
    for s in S:
        if (int(s["entry"]) in W or s["entry"] == "241809") and s["guid"] not in used: print(s["guid"], s["entry"], s["name"], s["x"], s["y"], "grp", s["leader"], "old route", route.get(int(s["guid"]), "-"))

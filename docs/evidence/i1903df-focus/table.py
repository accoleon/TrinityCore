#!/usr/bin/env python3
"""The check's table from the outputs of focus_order.py: the log beside each wave, the first gather's Spirit of Hunger (party ac: its first Spirit).

table.py base-lq31.txt w1.txt ...
"""
import re
import sys

POTION = re.compile(r"(?:Potion of \w+|Light's Potential|Liquid Luster)@([+-][\d.]+)")


def read(path):
    out, now = {}, None
    for line in open(path):
        if line.startswith("## "):
            suffix, side = line.split()[1:3]
            now = out.setdefault((suffix, side), {"spirits": 0, "share": {}, "potion": {}, "effigy": [], "deaths": []})
        elif line.startswith("  deaths ours"):
            out.setdefault((line.split()[2].rstrip(":"), "ours"), {"spirits": 0, "share": {}, "potion": {}, "effigy": [], "deaths": []})["deaths"] = [float(x) for x in re.findall(r"[\d.]+", line.split(":", 1)[1])]
        elif m := re.match(r"  Spirit ([\d.]+)-([\d.]+) s of the key, lived ([\d.]+); Feasts begun at \[(.*)\]", line):
            now["spirits"] += 1
            if now["spirits"] == 1:
                now.update(at=float(m[1]), end=float(m[2]), life=float(m[3]), feasts=len([x for x in m[4].split(",") if x.strip()]))
        elif now and now["spirits"] == 1 and (m := re.match(r"    (\w+)\s+0-15 (\S+)", line)):
            now["share"][m[1]] = m[2]
        elif now and now["spirits"] == 1 and (m := re.match(r"    burst (\w+): (.*)", line)):
            if p := POTION.search(m[2]):
                now["potion"][m[1]] = p[1]
        elif now and (m := re.match(r"  Effigy ([\d.]+) \S+ lived ([\d.]+)", line)):
            if now.get("at", 1e9) <= float(m[1]) <= now.get("end", 0):
                now["effigy"].append(m[2])
    return out


waves = [(p.rsplit(".", 1)[0], read(p)) for p in sys.argv[1:]]
names = ["log"] + [n for n, _ in waves]
for suffix in ("aa", "ab", "ac", "ad", "ae", "af", "ag"):
    columns = [waves[0][1][(suffix, "log")]] + [w.get((suffix, "ours"), {"share": {}, "potion": {}, "effigy": [], "deaths": []}) for _, w in waves]
    print(f"\n{suffix:22s}" + "".join(f"{n:>22s}" for n in names))
    rows = [("Spirit first hit, s", [c.get("at", "-") for c in columns]), ("Spirit life, s", [c.get("life", "-") for c in columns]),
            ("Feasts", [c.get("feasts", "-") for c in columns]), ("Effigy lives, s", [" ".join(c["effigy"][:3]) for c in columns])]
    for who in columns[0]["share"]:
        rows.append((f"{who} on the Spirit", [c["share"].get(who, "-") for c in columns]))
    for who in columns[0]["share"]:
        rows.append((f"{who} potion, s", [c["potion"].get(who, "-") for c in columns]))
    rows.append(("deaths by 130 s", ["?"] + [sum(t <= 130 for t in c["deaths"]) for c in columns[1:]]))
    for title, cells in rows:
        print(f"{title:22s}" + "".join(f"{str(x):>22s}" for x in cells))

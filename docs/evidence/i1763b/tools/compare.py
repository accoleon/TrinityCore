"""ours (pooled runs) against Warcraft Logs, per creature and ability: per hit, per cast, targets per cast, seconds per
cast per creature, damage per second per creature, and the ratio ours/retail of per cast and per second."""
import json, sys, collections
wcl = json.load(open(sys.argv[1])); ours_files = sys.argv[2:]
pool = collections.defaultdict(lambda: dict(amount=0, hits=0, casts=0)); life = collections.defaultdict(float); units = collections.defaultdict(int)
for f in ours_files:
    seen = set()
    for r in json.load(open(f)):
        k = (r["creature"], r["ability"]); p = pool[k]
        p["amount"] += r["amount"]; p["hits"] += r["hits"]; p["casts"] += r["casts"] or 0
        if r["creature"] not in seen:
            seen.add(r["creature"]); life[r["creature"]] += r["unit_s"]; units[r["creature"]] += r["units"]
ret = {(r["creature"], r["ability"]): r for r in wcl if r["ability"]}
rlife = {r["creature"]: r["unit_s"] for r in wcl if r["name"] == "(lifetime)"}
print("| creature | ability | per hit retail / ours | per cast retail / ours (ratio) | targets per cast retail / ours | s per cast per creature retail / ours | dps per creature retail / ours (ratio) |")
print("|---|---|---|---|---|---|---|")
for (c, a), p in sorted(pool.items()):
    aid = a if a else 1
    r = ret.get((c, aid))
    if not r: continue
    name = r["name"]
    oh = p["amount"] / p["hits"] if p["hits"] else 0
    oc = p["amount"] / p["casts"] if p["casts"] else None
    od = p["amount"] / life[c] if life[c] else None
    rc = r["per_cast"]; rd = r["dps_per_unit"]
    f = lambda v: "-" if v is None else ("%.1fk" % (v / 1000))
    ratio = lambda o, rr: "" if (o is None or not rr) else " (%.2f)" % (o / rr)
    print("| %s | %s %s | %s / %s | %s / %s%s | %s / %s | %s / %s | %s / %s%s |" % (c, aid, name, f(r["per_hit"]), f(oh), f(rc), f(oc), ratio(oc, rc),
        r["targets_per_cast"] or "-", round(p["hits"] / p["casts"], 1) if p["casts"] else "-",
        r["cast_every_s"] or "-", round(life[c] / p["casts"], 1) if p["casts"] else "-", f(rd), f(od), ratio(od, rd)))
print()
print("creature fight seconds (sum over creatures): " + ", ".join("%s retail %.0f s / ours %.0f s (%d units)" % (c, rlife.get(c, 0), life[c], units[c]) for c in sorted(life)))

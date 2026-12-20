#!/usr/bin/env python3
"""Pack membership from co-engagement, pooled over runs, against our creature_formations.

  packs.py UNITS.json [UNITS.json ...] --ours OUR_CREATURE.tsv --formations OUR_FORMATIONS.tsv [--match YD] [--engage S]

Each retail unit with a first-seen position (positions.py rules) is matched to the nearest spawn of the same creature id
within --match yards (else it is unmatched). Two matched spawns are co-engaged in a run when both units' first combat
events fall within --engage seconds. Over the runs where both spawns were engaged, the share engaged together is the
pack link; a link >= 0.8 over >= 4 runs is a retail pack edge. The connected components of those edges are retail packs,
printed beside our formation (leader) of each member.
"""
import json
import math
import sys
from collections import defaultdict


def opt(name, default):
    if name in sys.argv:
        return type(default)(sys.argv[sys.argv.index(name) + 1])
    return default


def main():
    files = []
    i = 1
    while i < len(sys.argv) and not sys.argv[i].startswith("--"):
        files.append(sys.argv[i])
        i += 1
    match, engage, max_dt = opt("--match", 10.0), opt("--engage", 2.5), opt("--max-dt", 3.0)
    lines = open(opt("--ours", "")).read().splitlines()
    hdr = lines[0].split("\t")
    ours = [dict(zip(hdr, l.split("\t"))) for l in lines[1:]]
    by_id = defaultdict(list)
    for r in ours:
        by_id[int(r["id"])].append(r)
    leader = {}
    fl = open(opt("--formations", "")).read().splitlines()
    for l in fl[1:]:
        a = l.split("\t")
        leader[a[1]] = a[0]
    runs = [r for f in files for r in json.load(open(f))]
    seen = defaultdict(set)      # guid -> runs engaged
    first = {}                   # (run, guid) -> first
    for run in runs:
        used = set()
        for u in sorted(run["units"].values(), key=lambda u: u["first"]):
            if not u["pos"] or u["pos_dt"] is None or u["pos_dt"] > max_dt:
                continue
            best, bd = None, None
            for r in by_id.get(u["id"], []):
                if r["guid"] in used:
                    continue
                d = math.dist(u["pos"], (float(r["x"]), float(r["y"])))
                if bd is None or d < bd:
                    best, bd = r, d
            if best is None or bd > match:
                continue
            used.add(best["guid"])
            seen[best["guid"]].add(run["code"])
            first[(run["code"], best["guid"])] = u["first"]
    guids = sorted(seen)
    edges = defaultdict(list)
    for a in range(len(guids)):
        for b in range(a + 1, len(guids)):
            ga, gb = guids[a], guids[b]
            both = seen[ga] & seen[gb]
            if len(both) < 4:
                continue
            together = sum(1 for c in both if abs(first[(c, ga)] - first[(c, gb)]) <= engage)
            if together / len(both) >= 0.8:
                edges[ga].append(gb)
                edges[gb].append(ga)
    name = {r["guid"]: r for r in ours}
    done = set()
    print("retail pack\tmembers (guid id name runs)\tour formation leaders\tverdict")
    n = 0
    for g in guids:
        if g in done:
            continue
        comp, stack = [], [g]
        while stack:
            x = stack.pop()
            if x in done:
                continue
            done.add(x)
            comp.append(x)
            stack += edges[x]
        n += 1
        leads = {leader.get(x, "-") for x in comp}
        if len(comp) == 1:
            verdict = "single" if leads == {"-"} or leader.get(comp[0]) == comp[0] else "linked here, alone in retail"
        elif "-" in leads or len(leads) > 1:
            verdict = "WRONG LINK"
        else:
            verdict = "ok"
        print("%d\t%s\t%s\t%s" % (n, "; ".join("%s %s %s %d" % (x, name[x]["id"], name[x]["name"], len(seen[x]))
                                                for x in sorted(comp)), ",".join(sorted(leads)), verdict))
    unseen = [r for r in ours if r["guid"] not in seen and r["AIName"] == "SmartAI"]
    print("\nour SmartAI spawns never matched by a retail unit: %d" % len(unseen))
    for r in unseen:
        print("  %s %s %s (%s, %s) formation %s" % (r["guid"], r["id"], r["name"], r["x"], r["y"], leader.get(r["guid"], "-")))


if __name__ == "__main__":
    main()

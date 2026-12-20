#!/usr/bin/env python3
"""Per creature id and spell: retail casts pooled over runs vs our SmartAI / C++ script.

  abilities.py UNITS.json [UNITS.json ...] --ours OUR_CREATURE.tsv --smart OUR_SMART.tsv [--min-units N]

Retail: casts and begincasts of each enemy unit (a begincast followed by its cast counts once), the first cast after the
unit's first combat event, the interval between a unit's casts, the runs and key levels it was seen in. Ours: the
SmartAI rows of the entry casting that spell (action 11, param1), else the creature's ScriptName (C++), else none.
"""
import json
import statistics
import sys
from collections import defaultdict


def opt(name, default):
    if name in sys.argv:
        return type(default)(sys.argv[sys.argv.index(name) + 1])
    return default


def med(v):
    return "%.1f" % statistics.median(v) if v else "-"


def p(v, q):
    if not v:
        return "-"
    v = sorted(v)
    return "%.1f" % v[min(len(v) - 1, int(q * len(v)))]


def main():
    files = []
    i = 1
    while i < len(sys.argv) and not sys.argv[i].startswith("--"):
        files.append(sys.argv[i])
        i += 1
    min_units = opt("--min-units", 3)
    lines = open(opt("--ours", "")).read().splitlines()
    hdr = lines[0].split("\t")
    script = {}
    for l in lines[1:]:
        r = dict(zip(hdr, l.split("\t")))
        script[int(r["id"])] = r["sn"] or r["ScriptName"] or ("SmartAI" if r["AIName"] == "SmartAI" else "")
    smart = defaultdict(lambda: defaultdict(list))
    sl = open(opt("--smart", "")).read().splitlines()
    sh = sl[0].split("\t")
    for l in sl[1:]:
        r = dict(zip(sh, l.split("\t")))
        if r["action_type"] == "11":
            smart[int(r["entryorguid"])][int(r["action_param1"])].append(
                "e%s %s-%s/%s-%s" % (r["event_type"], r["event_param1"], r["event_param2"], r["event_param3"],
                                     r["event_param4"]))
    runs = [r for f in files for r in json.load(open(f))]
    agg = defaultdict(lambda: {"casts": 0, "units": set(), "runs": set(), "keys": set(), "first": [], "rep": [],
                               "hp": []})
    names = {}
    units_of = defaultdict(int)
    for run in runs:
        for k, u in run["units"].items():
            names[u["id"]] = u["name"]
            units_of[u["id"]] += 1
            per = defaultdict(list)
            pending = {}
            for t, s, ty, tg, hp in u["casts"]:
                if ty == "begincast":
                    pending[s] = t
                    per[s].append((t, hp))
                elif ty == "cast":
                    if s in pending and t - pending.pop(s) <= 15:
                        continue
                    per[s].append((t, hp))
            for s, ts in per.items():
                a = agg[(u["id"], s)]
                a["casts"] += len(ts)
                a["units"].add((run["code"], k))
                a["runs"].add(run["code"])
                a["keys"].add(run["key"])
                a["first"].append(ts[0][0] - u["first"])
                a["rep"] += [b[0] - a_[0] for a_, b in zip(ts, ts[1:])]
                if ts[0][1] is not None:
                    a["hp"].append(ts[0][1])
    print("runs %d, keys %s" % (len(runs), sorted({r["key"] for r in runs})))
    print("id\tname\tspell\tcasts\tunits\tunits seen\truns\tkeys\tfirst s med (p10-p90)\trepeat s med (p10-p90)\t"
          "hp at 1st\tours")
    for (cid, s), a in sorted(agg.items(), key=lambda x: (names[x[0][0]], x[0][1])):
        if len(a["units"]) < min_units:
            continue
        ours = smart[cid].get(s)
        if ours:
            mine = "SmartAI " + "; ".join(ours)
        elif script.get(cid) and script[cid] != "SmartAI":
            mine = "C++ " + script[cid]
        elif cid not in script:
            mine = "no spawn"
        else:
            mine = "NONE"
        keys = sorted(a["keys"])
        print("%d\t%s\t%d\t%d\t%d\t%d\t%d\t%s\t%s (%s-%s)\t%s (%s-%s)\t%s\t%s" % (
            cid, names[cid], s, a["casts"], len(a["units"]), units_of[cid], len(a["runs"]),
            "%d-%d" % (keys[0], keys[-1]), med(a["first"]), p(a["first"], .1), p(a["first"], .9),
            med(a["rep"]), p(a["rep"], .1), p(a["rep"], .9), med(a["hp"]), mine))


if __name__ == "__main__":
    main()

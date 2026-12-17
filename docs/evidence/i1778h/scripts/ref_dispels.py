#!/usr/bin/env python3
"""Essence Rend dispels in the stored raid finder Nek'zali reference kills (Warcraft Logs events).

usage: ref_dispels.py <reference dir>

Reads `ref-<code>-<fight>.json` (wcl-ref events --ability 1287434 --json: applydebuff/removedebuff/damage) and
`disp-<code>-<fight>.json` (wcl-ref events --type dispel --ability <every healer and class dispel> --json) per kill.
An application is an `applydebuff` on a target; it ends at that target's next `removedebuff`. It is dispelled when a
`dispel` event lands on the same target within MATCH_S of the removal (Warcraft Logs' dispel event carries no removed
aura id, so the target and time pair them); a removal at EXPIRE_S or later is an expiry; an earlier removal with no
dispel is `other` (a death, an immunity or a removal Warcraft Logs records no dispel for). Doubled = two or more dispel
events on one application's target between its landing and MATCH_S after its removal.
"""
import glob
import json
import os
import statistics
import sys
from collections import Counter, defaultdict

MATCH_S = 0.15
EXPIRE_S = 14.9


def kills(ref_dir):
    for f in sorted(glob.glob(os.path.join(ref_dir, "ref-*.json"))):
        key = os.path.basename(f)[4:-5]
        ref = json.load(open(f))["kills"][0]
        disp = json.load(open(os.path.join(ref_dir, f"disp-{key}.json")))["kills"][0]
        yield key, ref, disp


def analyse(ref, disp):
    ev = sorted((e for e in ref["events"] if e["type"] in ("applydebuff", "removedebuff")), key=lambda e: e["t_s"])
    dispels = sorted(disp["events"], key=lambda e: e["t_s"])
    open_, apps = {}, []
    for e in ev:
        if e["type"] == "applydebuff":
            if e["target"] in open_:
                apps.append(dict(open_.pop(e["target"]), end=e["t_s"], why="reapplied"))
            open_[e["target"]] = {"target": e["target"], "t": e["t_s"]}
        elif e["target"] in open_:
            a = open_.pop(e["target"])
            a["end"] = e["t_s"]
            apps.append(a)
    for a in open_.values():
        apps.append(dict(a, end=ref["duration_s"], why="fight_end"))
    for a in apps:
        if "why" in a:
            continue
        hits = [d for d in dispels if d["target"] == a["target"] and a["t"] <= d["t_s"] <= a["end"] + MATCH_S]
        at_end = [d for d in hits if abs(d["t_s"] - a["end"]) <= MATCH_S]
        a["dispels"] = len(hits)
        if at_end:
            a["why"], a["by"], a["spell"] = "dispel", at_end[0]["source"].split("#")[0], at_end[0]["ability_name"]
        elif a["end"] - a["t"] >= EXPIRE_S:
            a["why"] = "expire"
        else:
            a["why"] = "other"
        a["age_s"] = round(a["end"] - a["t"], 2)
    return apps, len(dispels)


def main():
    ref_dir = sys.argv[1]
    rows, pooled = [], []
    by = Counter()
    print("| kill | s | Rend apps | dispelled | expired | other early | ended by fight/reapply | doubled | dispel events (all auras) | median s | worst s |")
    print("|---|---|---|---|---|---|---|---|---|---|---|")
    for key, ref, disp in kills(ref_dir):
        apps, n_disp = analyse(ref, disp)
        why = Counter(a["why"] for a in apps)
        ages = [a["age_s"] for a in apps if a["why"] == "dispel"]
        doubled = sum(1 for a in apps if a.get("dispels", 0) >= 2)
        for a in apps:
            if a["why"] == "dispel":
                by[f"{a['by']} {a['spell']}"] += 1
        pooled += apps
        print(f"| {key} | {ref['duration_s']} | {len(apps)} | {why['dispel']} | {why['expire']} | {why['other']} | "
              f"{why['fight_end'] + why['reapplied']} | {doubled} | {n_disp} | "
              f"{round(statistics.median(ages), 1) if ages else '-'} | {max(ages) if ages else '-'} |")
    ages = [a["age_s"] for a in pooled if a["why"] == "dispel"]
    why = Counter(a["why"] for a in pooled)
    print()
    print(f"pooled: applications {len(pooled)}, dispelled {why['dispel']} ({round(why['dispel'] / len(pooled), 3)}), expired "
          f"{why['expire']}, other early {why['other']}, fight end/reapplied {why['fight_end'] + why['reapplied']}, doubled "
          f"{sum(1 for a in pooled if a.get('dispels', 0) >= 2)}; landing to dispel median {round(statistics.median(ages), 2)} s, "
          f"worst {max(ages)} s, best {min(ages)} s (n={len(ages)})")
    print("who dispelled: " + ", ".join(f"{k} {v}" for k, v in by.most_common()))


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""Sszorak (encounter 3420) bot pulls against the stored retail reference kill.

Usage: sszorak_vs_reference.py REFERENCE.txt PULL.json [PULL.json ...]

REFERENCE.txt is docs/reference/venomous-abyss-wcl/3420-sszorak.txt (root repo); each PULL.json is
`telemetry <slice> encounter <id> --wcl --json`. Prints, pooled over the pulls: kill time, raid damage done and
taken per second, deaths, each spec's damage per second against the reference kill's players of that spec, and
damage taken per second by ability against the reference.
"""
import json
import re
import statistics
import sys
from collections import defaultdict


def read_reference(path):
    ref = {"spec": defaultdict(list), "taken": {}}
    section = None
    for line in open(path):
        m = re.match(r"reference \S+: .* kill ([\d.]+) s.*raid damage taken (\d+) k/s; deaths (\d+)", line)
        if m:
            ref["kill"], ref["taken_rate"], ref["deaths"] = float(m[1]), float(m[2]) * 1000, int(m[3])
            continue
        m = re.match(r"\s+raid damage done ([\d.]+) M/s", line)
        if m:
            ref["done_rate"] = float(m[1]) * 1e6
            continue
        if "damage done per player" in line:
            section = "spec"
            continue
        if line.startswith("median damage taken"):
            section = "taken"
            continue
        if section == "spec":
            m = re.match(r"\s+(\S+-\S+)\s+([\d.]+) k/s", line)
            if m:
                ref["spec"][m[1]].append(float(m[2]) * 1000)
        elif section == "taken":
            m = re.match(r"\s+(\d+) (.+?)\s+([\d.]+) k/s", line)
            if m:
                ref["taken"][int(m[1])] = (m[2].strip(), float(m[3]) * 1000)
    return ref


def main():
    ref = read_reference(sys.argv[1])
    pulls = [json.load(open(p)) for p in sys.argv[2:]]
    spec = defaultdict(list)
    taken = defaultdict(list)
    names = {}
    print(f"reference: kill {ref['kill']} s, raid damage done {ref['done_rate'] / 1e6:.2f} M/s, "
          f"taken {ref['taken_rate'] / 1e3:.0f} k/s, deaths {ref['deaths']}")
    for p in pulls:
        e = p["encounter"]
        dur = e["duration_s"]
        done = sum(r["amount"] for r in p["damage"])
        tk = sum(r["amount"] for r in p["taken"])
        deaths = sum(r["deaths"] for r in p["damage"])
        print(f"pull {e['id']} instance {e['instance_id']}: {e['result']} {dur:.1f} s, raid damage done "
              f"{done / dur / 1e6:.2f} M/s, taken {tk / dur / 1e3:.0f} k/s, deaths {deaths}")
        for r in p["damage"]:
            spec[r["spec"]].append(r["dps"])
        for a in p["abilities"]:
            taken[a["spell"]].append(a["amount"] / dur)
            names[a["spell"]] = a["ability"]
    print("\ndamage done per second by spec (bot mean over the pulls vs the reference kill's players of the spec)")
    print(f"{'spec':28} {'bots':>5} {'bot k/s':>8} {'ref n':>5} {'ref k/s':>8} {'ratio':>6}")
    for s in sorted(spec, key=lambda s: -statistics.mean(spec[s])):
        b = statistics.mean(spec[s])
        r = ref["spec"].get(s)
        rm = statistics.mean(r) if r else None
        print(f"{s:28} {len(spec[s]):5d} {b / 1e3:8.1f} {len(r) if r else 0:5d} "
              f"{(rm / 1e3) if rm else float('nan'):8.1f} {(b / rm) if rm else float('nan'):6.2f}")
    print("\ndamage taken per second by ability (bot mean over the pulls vs the reference kill)")
    print(f"{'spell':>8} {'ability':28} {'bot k/s':>8} {'ref k/s':>8}")
    ids = set(taken) | {i for i in ref["taken"] if ref["taken"][i][1] >= 1000}
    for i in sorted(ids, key=lambda i: -max(statistics.mean(taken[i]) if i in taken else 0, ref["taken"].get(i, ("", 0))[1])):
        b = statistics.mean(taken[i]) * len(taken[i]) / len(pulls) if i in taken else 0.0
        r = ref["taken"].get(i, (names.get(i, ""), 0.0))
        print(f"{i:8d} {(names.get(i) or r[0])[:28]:28} {b / 1e3:8.1f} {r[1] / 1e3:8.1f}")


if __name__ == "__main__":
    main()

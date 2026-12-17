#!/usr/bin/env python3
"""Per ability, the before and after waves against the default reference kill (telemetry --ref --json per pull): damage
taken (vs_ref), cast count (count_vs), cast interval (interval_vs) and first cast time (first_s / ref_first_s); the
median over each wave's pulls, flagged against 0.75-1.33, and the abilities inside the band before and outside after.

Usage: compare.py <telemetry dir> <before ids> <after ids>"""
import json, statistics, sys

d, before, after = sys.argv[1], sys.argv[2].split(","), sys.argv[3].split(",")
LO, HI = 0.75, 1.33


def load(ids):
    rows = {}
    for i in ids:
        ref = json.load(open(f"{d}/encounter-{i}-ref.json"))["ref"]
        for r in ref["damage_taken"]:
            rows.setdefault(("damage", f"{r['spell']} {r['ability']} ({r['source']})"), []).append(r["vs_ref"])
        for r in (ref["cast_times"] or {}).get("rows", []):
            name = f"{r['spell']} {r['name']}"
            rows.setdefault(("casts", name), []).append(r["count_vs"])
            rows.setdefault(("interval", name), []).append(r["interval_vs"])
            if r["first_s"] is not None and r["ref_first_s"]:
                rows.setdefault(("first", name), []).append(r["first_s"] / r["ref_first_s"])
    return rows


def med(xs):
    xs = [x for x in xs if x is not None]
    return statistics.median(xs) if xs else None


def flag(x):
    return "n/a" if x is None else ("ok" if LO <= x <= HI else ("low" if x < LO else "high"))


b, a = load(before), load(after)
fmt = lambda x: "-" if x is None else f"{x:.2f}"
print(f"{'measure':9s} {'ability':62s} {'before':>7s} {'flag':>5s} {'after':>7s} {'flag':>5s}")
worse = []
for key in sorted(set(b) | set(a)):
    mb, ma = med(b.get(key, [])), med(a.get(key, []))
    print(f"{key[0]:9s} {key[1][:62]:62s} {fmt(mb):>7s} {flag(mb):>5s} {fmt(ma):>7s} {flag(ma):>5s}")
    if flag(mb) == "ok" and flag(ma) not in ("ok", "n/a"):
        worse.append(key)
print()
print(f"inside 0.75-1.33 before and outside after: {len(worse)}")
for key in worse:
    print(f"  {key[0]} {key[1]}: before {fmt(med(b[key]))} {[fmt(x) for x in b[key]]}, after {fmt(med(a.get(key, [])))} "
          f"{[fmt(x) for x in a.get(key, [])]}")

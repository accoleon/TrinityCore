#!/usr/bin/env python3
"""Side-by-side table of encounter --ref --json files: result, duration, damage, healing, taken, deaths, and damage
taken by ability; with the before spread and each after value's position against it.

usage: sidebyside.py before:FILE[,FILE...] after:FILE[,FILE...]
"""
import json
import sys


def load(path):
    d = json.load(open(path))
    e = d["encounter"]
    return {
        "label": f"enc{e['id']}",
        "result": e["result"],
        "duration_s": e["duration_s"],
        "damage_done": sum(r["amount"] for r in d["damage"]) / 1e6,
        "healing_done": sum(r["amount"] for r in d["healing"]) / 1e6,
        "damage_taken": sum(r["amount"] for r in d["taken"]) / 1e6,
        "deaths": len(d["deaths"]),
        "death_list": "; ".join(f"{x['player']} {x['t']} {x['ability']}" for x in d["deaths"]),
        "abilities": {a["ability"]: a["amount"] / 1e6 for a in d["abilities"]},
    }


def main():
    groups = {}
    for arg in sys.argv[1:]:
        side, files = arg.split(":", 1)
        groups[side] = [load(f) for f in files.split(",")]
    before, after = groups["before"], groups["after"]
    cols = [f"before-{p['label']}" for p in before] + [f"after-{p['label']}" for p in after]
    allp = before + after
    print("| metric | " + " | ".join(cols) + " | before spread | after outside spread |")
    print("|---|" + "---|" * (len(cols) + 2))

    def row(name, fmt, get):
        vals = [get(p) for p in allp]
        bvals = [get(p) for p in before]
        lo, hi = min(bvals), max(bvals)
        out = []
        for p in after:
            v = get(p)
            if v < lo:
                out.append(f"{p['label']} {fmt.format(v)} ({(v - lo) / lo * 100 if lo else 0:+.1f}% below)")
            elif v > hi:
                out.append(f"{p['label']} {fmt.format(v)} ({(v - hi) / hi * 100 if hi else 0:+.1f}% above)")
        print(f"| {name} | " + " | ".join(fmt.format(v) for v in vals) + f" | {fmt.format(lo)}-{fmt.format(hi)} | "
              + ("; ".join(out) if out else "none") + " |")

    print("| result | " + " | ".join(p["result"] for p in allp) + " | | |")
    row("duration_s", "{:.1f}", lambda p: p["duration_s"])
    row("damage_done (M)", "{:.1f}", lambda p: p["damage_done"])
    row("healing_done (M)", "{:.1f}", lambda p: p["healing_done"])
    row("damage_taken (M)", "{:.1f}", lambda p: p["damage_taken"])
    row("deaths", "{}", lambda p: p["deaths"])
    print()
    print("| damage taken by ability (M) | " + " | ".join(cols) + " | before spread | after outside spread |")
    print("|---|" + "---|" * (len(cols) + 2))
    names = sorted({a for p in allp for a in p["abilities"]}, key=lambda a: -max(p["abilities"].get(a, 0) for p in allp))
    for a in names[:14]:
        row(a, "{:.2f}", lambda p, a=a: p["abilities"].get(a, 0.0))
    print()
    for p in allp:
        if p["death_list"]:
            print(f"- deaths {p['label']}: {p['death_list']}")


if __name__ == "__main__":
    main()

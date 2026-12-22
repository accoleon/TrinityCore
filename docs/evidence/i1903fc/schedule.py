#!/usr/bin/env python3
"""The Hoardmonger's casts by our script beside the logged kills of +21 or more, each at that kill's own boss health curve.
Both scripts are replayed in 50 ms steps: `old` (every ability repeats 40 s after its last cast, the EventMap stands still while a pile
holds the boss, Spoiled Supplies ignores piles) and `new` (one energy cycle, a pause after a pile). A leap is taken as 1.0 s.
usage: schedule.py kills.json [LEVEL]      (kills.json from ../i1903ev/refkills.py kills.json 14)"""
import json, statistics as st, sys
CAST = {"bellow": 3000, "slam": 4000, "pile": 1000}
NAME = {1234681: "bellow", 1235125: "bellow", 1234021: "slam", 1235129: "slam", 1234233: "supplies", 1235075: "pile", 1235072: "pile", 1235076: "pile"}
STEP = 50

def curve(kill):
    """(first hit s, [seconds the boss's health first stands under 90, 70 and 40 percent])"""
    boss = {i for i, g in kill["npc"].items() if g == 241812}
    rows = [r for k, v in kill["pos"].items() if k.split(".")[0] in boss for r in v]
    first = next(r[0] for r in rows if r[4] < r[5])
    return first, [next((r[0] for r in rows if 100 * r[4] / r[5] < q), None) for q in (90, 70, 40)]

def logged(kill):
    boss = {i for i, g in kill["npc"].items() if g == 241812}
    out = []
    for e in kill["ecasts"]:
        n = NAME.get(e["abilityGameID"])
        if n and str(e["sourceID"]) in boss and e["type"] == ("cast" if n == "supplies" else "begincast"): out.append((e["t"], n, e["abilityGameID"]))
    return out

def script(rule, crossings, dur):
    """[(s, ability)] of the cast starts, times from the first hit."""
    out, started, busy, pile, recover, slam = [], 0, 0, 0, 0, 0
    cycle = 9800 if rule == "new" else 11200
    due = {"bellow": 6000, "slam": 16600 if rule == "new" else 18000}
    clock = 0
    for now in range(0, int(dur * 1000), STEP):
        full = 40100 if rule == "new" else 40000
        cycle = min(cycle + STEP, full)
        casting = now < busy
        if rule == "new": clock += STEP; recover = max(0, recover - STEP)
        if cycle >= full and not casting and not (rule == "new" and (pile or recover or slam)):
            out.append((now / 1000, "supplies")); cycle = 0
            if rule == "new": due = {"bellow": clock + 15800, "slam": clock + 26400}
        if pile:
            if now >= pile:
                out.append((now / 1000, "pile")); busy = now + CAST["pile"]; pile = 0; recover = CAST["pile"] + 2500 if rule == "new" else 0
            continue
        if slam:
            if now >= slam and not casting: out.append((now / 1000, "slam")); busy = now + CAST["slam"]; slam = 0
            continue
        if rule == "old": clock += STEP
        if casting: continue
        crossed = sum(1 for c in crossings if c is not None and c * 1000 <= now)
        if started < crossed: started += 1; pile = now + 1000; continue
        if recover: continue
        name = min(due, key=due.get)
        if due[name] > clock: continue
        due[name] = clock + 40000 if rule == "old" else clock + full - cycle + (15800 if name == "bellow" else 26400)
        if name == "bellow": out.append((now / 1000, "bellow")); busy = now + CAST["bellow"]
        else: slam = now + (1100 if rule == "new" else 1000)
    return out

if __name__ == "__main__":
    args = sys.argv[1:]
    level = int(args[1]) if len(args) > 1 else 21
    err = {"old": {}, "new": {}}
    for kill in sorted(json.load(open(args[0])), key=lambda k: -k["level"]):
        if kill["level"] < level: continue
        first, cross = curve(kill); log = logged(kill)
        cross = [c - first if c is not None else None for c in cross]
        runs = {r: script(r, cross, kill["dur"] - first) for r in err}
        print(f"== {kill['run']} +{kill['level']}, {kill['dur']:.0f} s, first hit {first:.1f} s, health under 90/70/40% at {[c and round(c, 1) for c in cross]} s after it")
        for n in ("bellow", "slam", "supplies", "pile"):
            a = [t - first for t, m, _ in log if m == n]
            line = f"  {n:9s} retail {' '.join(f'{t:6.1f}' for t in a)}"
            for r in runs:
                b = [t for t, m in runs[r] if m == n]
                d = [y - x for x, y in zip(a, b)]
                err[r].setdefault(n, []).extend(d)
                line += f"\n            {r:3s}   {' '.join(f'{t:6.1f}' for t in b)}   number {len(b)} against {len(a)}, last {d[-1]:+.1f} s"
            print(line)
    for r in err:
        print(r, {n: f"n {len(v)}, median |difference| {st.median(map(abs, v)):.1f} s, largest {max(v, key=abs):+.1f} s" for n, v in err[r].items()})

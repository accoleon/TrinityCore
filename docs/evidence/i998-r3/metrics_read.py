#!/usr/bin/env python3
"""Threat-per-damage read over a Bots.log with Bot.Debug.CombatMetrics = 1 (item 998, run 3).

usage: metrics_read.py Bots.log TANK [TANK...]

v1: from the last `combatmetrics threat:` line per (enemy guid), each tank's threat and its own
    damage to that enemy (`dealt N`), for enemies it never taunted; ratio = threat / dealt.
    Expected about 10.5 (the tank spec aura +950%) plus healing threat.
v2: every `combatmetrics taunt:` line with a threat read (threat per damage across the window).
v3: `holds its swing` lines per bot and reference; enemies whose holder is a non-tank while a
    tank is the holder of another enemy in the same threat block.
"""
import re
import sys
from collections import Counter, defaultdict

THREAT = re.compile(r"^(\S+) INFO combatmetrics threat: enemy '([^']+)' \(entry (\d+), guid (\d+)\) holder '([^']*)' .*?totals: (.*)$")
MEMBER = re.compile(r"'([^']+)' \(guid \d+\) \[[^\]]*\] ([\d.]+) dealt (\d+)( taunted)?")
TAUNT = re.compile(r"^(\S+) INFO combatmetrics taunt: '([^']+)' on '([^']+)' \(entry \d+, guid (\d+)\) aura (\d+)% over (\d+) ms: (.*)$")
HOLD = re.compile(r"Bot '([^']+)' holds its swing on '([^']+)' \(entry \d+\): (.*)$")
PICK = re.compile(r"Bot '([^']+)' assists '[^']+': attacking '[^']+' \(entry \d+\) - (.*)$")
HOLD_REF = re.compile(r"of '([^']+)'s ([\d.]+)")


def main():
    path, tanks = sys.argv[1], set(sys.argv[2:])
    last = {}
    blocks = defaultdict(list)  # timestamp -> [(enemy, holder, members)]
    taunts = []
    holds = Counter()
    with open(path, errors="replace") as f:
        for line in f:
            m = THREAT.match(line)
            if m:
                ts, name, entry, guid, holder, totals = m.groups()
                members = {mm.group(1): (float(mm.group(2)), int(mm.group(3)), bool(mm.group(4)))
                           for mm in MEMBER.finditer(totals)}
                last[guid] = (ts, name, holder, members)
                blocks[ts].append((name, guid, holder, members))
                continue
            m = TAUNT.match(line)
            if m:
                taunts.append(m.groups())
                continue
            m = HOLD.search(line)
            if m:
                ref = HOLD_REF.search(m.group(3))
                holds[(m.group(1), ref.group(1) if ref else "wait-for-attack")] += 1

    print("== v1: tank threat per point of its own damage (enemies it never taunted; last threat block per enemy)")
    for tank in sorted(tanks):
        ratios = []
        for guid, (ts, name, holder, members) in sorted(last.items(), key=lambda kv: kv[1][0]):
            if tank not in members:
                continue
            threat, dealt, taunted = members[tank]
            if taunted or dealt < 50:
                continue
            ratios.append(threat / dealt)
            print(f"  {tank} {ts} '{name}' guid {guid}: threat {threat:.1f} dealt {dealt} -> {threat / dealt:.2f}")
        if ratios:
            ratios.sort()
            print(f"  {tank}: {len(ratios)} enemies, median {ratios[len(ratios) // 2]:.2f}, min {ratios[0]:.2f}, max {ratios[-1]:.2f}")
        else:
            print(f"  {tank}: no enemy with dealt >= 50 and no taunt")

    print("== v2: taunt windows (threat per point of damage across the aura)")
    for ts, who, name, guid, pct, ms, rest in taunts:
        if who in tanks or "--all" in sys.argv:
            print(f"  {ts} {who} -> '{name}' guid {guid} aura {pct}% {ms} ms: {rest}")

    print("== v3: holds its swing, by (bot, reference)")
    for (bot, ref), n in holds.most_common():
        print(f"  {bot} against {ref}: {n}")
    loose = 0
    seen = 0
    for ts, rows in sorted(blocks.items()):
        tank_holds = any(holder in tanks for _, _, holder, _ in rows)
        for name, guid, holder, members in rows:
            if not members:
                continue
            seen += 1
            if tank_holds and holder not in tanks and holder in members:
                loose += 1
    print(f"  threat-block rows with a member holder: {seen}; held by a non-tank while a tank holds another enemy in the same block: {loose}")
    passed = []
    tank_rows = 0
    for ts, rows in sorted(blocks.items()):
        for name, guid, holder, members in rows:
            if holder not in tanks or holder not in members:
                continue
            tank_rows += 1
            mine = members[holder][0]
            over = [(m, v[0]) for m, v in members.items() if m not in tanks and v[0] > mine]
            if over:
                passed.append((ts, name, guid, holder, mine, over))
    print(f"  rows held by a tank: {tank_rows}; of them a non-tank above the tank's threat: {len(passed)}")
    for ts, name, guid, holder, mine, over in passed:
        print(f"    {ts} '{name}' guid {guid}: {holder} {mine:.1f}; " + ", ".join(f"{m} {v:.1f}" for m, v in over))

    # The tank's own pick lines (comparable with a log that has no threat blocks).
    picks = Counter()
    with open(path, errors="replace") as f:
        for line in f:
            m = PICK.search(line)
            if m and m.group(1) in tanks:
                reason = m.group(2)
                kind = ("loose" if "(loose)" in reason else "slipping" if "slipping" in reason
                        else "held" if "(held)" in reason else "other")
                picks[(m.group(1), kind)] += 1
    for (tank, kind), n in sorted(picks.items()):
        print(f"  {tank} picks '{kind}': {n}")


if __name__ == "__main__":
    main()

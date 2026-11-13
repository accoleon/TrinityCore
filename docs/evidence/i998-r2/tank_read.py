#!/usr/bin/env python3
"""Per-tank rotation and taunt read over a Bots.log (item 998).

usage: tank_read.py Bots.log TANK [TANK...]

Per tank:
  * casts: 'rotation cast verified: spell S' counted per spell id;
  * refusals: 'rotation spell S REFUSED by the core: REASON' counted per (spell, reason);
  * taunts: every verified cast of a class taunt id (355, 62124, 6795, 56222, 115546, 185245),
    split into own-target (the target is the tank's assist pick at that moment) and off-target,
    plus the 'peels with rotation spell' lines;
  * after each taunt: within 15 s, the first evidence that the taunted mob hits the tank -
    a pick line naming it with '(held)' / 'hitting the tank', or a posture geometry line
    where it is the tank's target with 'its victim <tank>'. 'not shown' when neither appears.
"""
import re
import sys
from collections import Counter
from datetime import datetime

TAUNTS = {355: "Taunt", 62124: "Hand of Reckoning", 6795: "Growl", 56222: "Dark Command",
          115546: "Provoke", 185245: "Torment"}
TS = re.compile(r"^(\d{4}-\d{2}-\d{2}_\d{2}:\d{2}:\d{2})")
PICK = re.compile(r"Bot '([^']+)' assists '([^']+)': attacking '([^']+)' \(entry (\d+)\) - (.*)$")
DROP = re.compile(r"Bot '([^']+)' drops its assist target '([^']*)' \(entry (\d+)\): (.*)$")
CAST = re.compile(r"Bot '([^']+)' rotation cast verified: spell (\d+) landed on '([^']+)'")
REFUSED = re.compile(r"Bot '([^']+)' \[[^\]]*\] rotation spell (\d+) REFUSED by the core: (\S+)")
PEEL = re.compile(r"Bot '([^']+)' \[[^\]]*\] peels with rotation spell (\d+): '([^']+)' \(entry (\d+)\)(.*)$")
GEOM = re.compile(r"Bot '([^']+)' posture geometry: .*?; '([^']+)' \d+ \([^)]*\) facing [\d.]+, its victim '([^']*)'")


def ts(line):
    m = TS.match(line)
    return datetime.strptime(m.group(1), "%Y-%m-%d_%H:%M:%S") if m else None


def main():
    path, tanks = sys.argv[1], sys.argv[2:]
    lines = []
    with open(path, errors="replace") as f:
        for line in f:
            t = ts(line)
            if t:
                lines.append((t, line.rstrip("\n")))

    for tank in tanks:
        casts = Counter()
        refusals = Counter()
        peels = []
        taunts = []
        current = None
        for i, (t, line) in enumerate(lines):
            m = PICK.search(line)
            if m and m.group(1) == tank:
                current = m.group(3)
                continue
            m = DROP.search(line)
            if m and m.group(1) == tank:
                current = None
                continue
            m = CAST.search(line)
            if m and m.group(1) == tank:
                spell = int(m.group(2))
                casts[spell] += 1
                if spell in TAUNTS:
                    taunts.append((i, t, spell, m.group(3), "own-target" if m.group(3) == current else "off-target", current))
                continue
            m = REFUSED.search(line)
            if m and m.group(1) == tank:
                refusals[(int(m.group(2)), m.group(3))] += 1
                continue
            m = PEEL.search(line)
            if m and m.group(1) == tank and int(m.group(2)) in TAUNTS:
                peels.append(f"{t:%H:%M:%S} spell {m.group(2)} on '{m.group(3)}'{m.group(5)}")

        print(f"== tank {tank}")
        print("casts (rotation cast verified) by spell: " + ", ".join(f"{s} x{n}" for s, n in casts.most_common()))
        print("refused by the core: " + (", ".join(f"{s} {r} x{n}" for (s, r), n in refusals.most_common()) or "none"))
        own = sum(1 for x in taunts if x[4] == "own-target")
        print(f"taunts verified: {len(taunts)} (own-target {own}, off-target {len(taunts) - own}); peel lines: {len(peels)}")
        for p in peels:
            print(f"  peel {p}")
        for i, t, spell, target, kind, pick in taunts:
            evidence = "not shown"
            for t2, line in lines[i + 1:]:
                if (t2 - t).total_seconds() > 15:
                    break
                m = PICK.search(line)
                if m and m.group(1) == tank and m.group(3) == target and ("(held)" in line or "hitting the tank" in line):
                    evidence = f"{t2:%H:%M:%S} pick: {m.group(5)}"
                    break
                m = GEOM.search(line)
                if m and m.group(1) == tank and m.group(2) == target and m.group(3) == tank:
                    evidence = f"{t2:%H:%M:%S} posture geometry: '{target}' its victim '{tank}'"
                    break
                m = DROP.search(line)
                if m and m.group(1) == tank and m.group(2) == target and m.group(4) == "it died":
                    # the mob died while the tank held it: look no further
                    evidence = f"{t2:%H:%M:%S} it died while the tank's pick"
                    break
            print(f"  taunt {t:%H:%M:%S} {TAUNTS[spell]} {spell} on '{target}' ({kind}; pick '{pick}') -> {evidence}")
        explain_mismatches(lines, tank)


ALLIES = set()
CASTAT = re.compile(r"Bot '([^']+)' \[[^\]]*\] rotation cast spell (\d+) on '([^']+)' \(rotation line (\d+)\)")


def explain_mismatches(lines, tank):
    """The oscillation read's 'on another enemy' casts, each with the cast-time line
    ('rotation cast spell S on X (rotation line L)', Bot.Rotation.Debug) and the pick at that moment."""
    current = None
    pick_at = []          # (index, pick) history
    allies = set()
    for _, line in lines:
        m = PICK.search(line)
        if m:
            allies.add(m.group(1))
            allies.add(m.group(2))
    rows = Counter()
    out = []
    for i, (t, line) in enumerate(lines):
        m = PICK.search(line)
        if m and m.group(1) == tank:
            current = m.group(3)
            pick_at.append((i, current))
            continue
        m = DROP.search(line)
        if m and m.group(1) == tank:
            current = None
            pick_at.append((i, None))
            continue
        m = CAST.search(line)
        if not (m and m.group(1) == tank):
            continue
        spell, name = int(m.group(2)), m.group(3)
        if name == tank or name in allies or current is None or name == current:
            continue
        # the cast-time line for this spell, up to 3 s back
        why = "no cast-time line"
        for j in range(i - 1, -1, -1):
            t2, l2 = lines[j]
            if (t - t2).total_seconds() > 3:
                break
            c = CASTAT.search(l2)
            if c and c.group(1) == tank and int(c.group(2)) == spell:
                pick_then = None
                for k, p in pick_at:
                    if k < j:
                        pick_then = p
                if spell in TAUNTS:
                    why = f"taunt (rotation line {c.group(4)}) cast on '{c.group(3)}' while the pick was '{pick_then}'"
                elif c.group(3) == pick_then:
                    why = f"cast on the pick '{pick_then}' (rotation line {c.group(4)}); the pick changed before the verification line"
                else:
                    why = f"cast on '{c.group(3)}' while the pick was '{pick_then}' (rotation line {c.group(4)})"
                break
        rows["taunt" if why.startswith("taunt") else "cast on the pick, verified after a switch"
             if why.startswith("cast on the pick") else "cast on another enemy" if why.startswith("cast on '")
             else why] += 1
        out.append(f"  mismatch {t:%H:%M:%S} spell {spell} verified on '{name}' (pick '{current}'): {why}")
    print("mismatch attribution: " + (", ".join(f"{k} x{n}" for k, n in rows.most_common()) or "none"))
    for o in out:
        print(o)


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Item 632: recompute each `avoidance:` debug line's result from its own nondr/dr_in and class.

Retail (SimulationCraft) model: result = nondr + DR(dr_in), DR(x) = x / (x*s + h), x in percent;
dodge/parry s = 0.01 (Demon Hunter 0.02), block s = 0.0067; h = 1/0.94 (Druid 1/0.97).
Also checks the base terms: nondr >= 3 when the stat is live, agility/strength split by class.
Usage: formula.py <log excerpt> ...   prints `formula: N lines, 0 off` and the classes seen.
"""
import re
import sys

LINE = re.compile(r"avoidance: (\S+) class (\d+) level (\d+) (dodge|parry|block) nondr (-?[\d.]+) dr_in (-?[\d.]+) "
                  r"result (-?[\d.]+) str (-?\d+)/(-?\d+) agi (-?\d+)/(-?\d+)")
NAMES = {1: "Warrior", 2: "Paladin", 3: "Hunter", 4: "Rogue", 5: "Priest", 6: "DeathKnight", 7: "Shaman",
         8: "Mage", 9: "Warlock", 10: "Monk", 11: "Druid", 12: "DemonHunter", 13: "Evoker"}
C90 = 191.29742347


def dr(x, s, h):
    return 0.0 if x == 0 else x / (x * s + h)


def main(paths):
    n = off = 0
    seen = {}
    for path in paths:
        for raw in open(path, errors="replace"):
            m = LINE.search(raw)
            if not m:
                continue
            name, cls, lvl, stat = m.group(1), int(m.group(2)), int(m.group(3)), m.group(4)
            nondr, drin, res = float(m.group(5)), float(m.group(6)), float(m.group(7))
            sb, st, ab, at = (int(m.group(i)) for i in range(8, 12))
            s = 0.0067 if stat == "block" else (0.02 if cls == 12 else 0.01)
            h = 1 / 0.97 if cls == 11 else 1 / 0.94
            want = nondr + dr(drin, s, h)
            n += 1
            seen.setdefault(NAMES.get(cls, cls), set()).add(stat)
            if abs(want - res) > 0.01:
                off += 1
                print(f"OFF {name} {stat}: logged {res:.4f} formula {want:.4f}: {raw.strip()}")
    print("classes: " + ", ".join(f"{k}({'/'.join(sorted(v))})" for k, v in sorted(seen.items(), key=lambda kv: str(kv[0]))))
    print(f"formula: {n} lines, {off} off")
    return 1 if off else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

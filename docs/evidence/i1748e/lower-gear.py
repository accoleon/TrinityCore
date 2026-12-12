#!/usr/bin/env python3
"""Rewrite a stage file's SimulationCraft gear lines to one item level: every bonus list that sets an item level
(ItemBonus Type 1 flat level, 34 upgrade track, 49 scaling config, 51 level curve) is dropped and TARGET (a bonus
list with one Type 49 scaling config) is appended. Items, enchants, gems, sockets, stats and talents are kept.

usage: lower-gear.py IN.stage OUT.stage TARGET_BONUS   (13442 = scaling config 183, item level 214, rare)
"""
import re, subprocess, sys
from functools import lru_cache

WOWDB2 = "/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2"
LEVEL_TYPES = {1, 34, 49, 51}


@lru_cache(None)
def types(bonus):
    out = subprocess.run([WOWDB2, "find", "ItemBonus", "--where", f"ParentItemBonusListID={bonus}"],
                         capture_output=True, text=True).stdout
    return {int(m) for m in re.findall(r"\bType=(\d+)", out)}


def main():
    src, dst, target = sys.argv[1], sys.argv[2], sys.argv[3]
    lines = []
    for line in open(src):
        m = re.match(r"(\s+\w+=,id=\d+)(,bonus_id=([\d/]+))?(.*)$", line.rstrip("\n"))
        if m and "id=" in line and "bonus_id" in line or (m and m.group(1)):
            head, _, bonus, tail = m.groups()
            kept = [b for b in (bonus or "").split("/") if b and not (types(int(b)) & LEVEL_TYPES)]
            line = f"{head},bonus_id={'/'.join(kept + [target])}{tail}\n"
        lines.append(line if line.endswith("\n") else line + "\n")
    open(dst, "w").writelines(lines)


main()

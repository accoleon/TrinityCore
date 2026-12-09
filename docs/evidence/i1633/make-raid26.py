#!/usr/bin/env python3
"""Build raid26.stage (the item 1385 run 4 raid finder set) from its recorded sources.

race/class/gender: raid26-bots.i1385j.tsv (slice i1385j's characters rows, read only); the three run 4 bots that
slice does not hold (Edward, Raiford, Jairund) are Human male of the class staging.sql line 1 names.
spec: run4/gear-after.txt (the `.bots gear all` read-back after run 4's `.bots spec`); Phillip, absent there, from
i1385j's primarySpecialization (259, Assassination); Edward, absent everywhere, Subtlety (gear.json's most sampled
rogue spec). level: 90, Phillip 89 (run 4's level-89 control).
gear: run4/gear-staging.lines, one simc slot line per `.bots give <bot> <id> <count> <ctx> <bonus;list> <slot>`;
Edward has none there and gets run 4's `.bots gear Edward provision dps raid` (run4/gear-retry.out); Phillip has none.
"""
import sys

RACES = {1: "Human", 3: "Dwarf", 4: "NightElf", 22: "Worgen", 29: "VoidElf", 52: "Dracthyr", 86: "Haranir"}
CLASSES = {1: "Warrior", 2: "Paladin", 3: "Hunter", 4: "Rogue", 5: "Priest", 7: "Shaman", 8: "Mage", 9: "Warlock",
           10: "Monk", 11: "Druid", 12: "DemonHunter", 13: "Evoker"}
SLOTS = {0: "head", 1: "neck", 2: "shoulder", 4: "chest", 5: "waist", 6: "legs", 7: "feet", 8: "wrist", 9: "hands",
         10: "finger1", 11: "finger2", 12: "trinket1", 13: "trinket2", 14: "back", 15: "main_hand", 16: "off_hand"}
ORDER = "Phillip,Agdem,Yves,Sarsam,Halsey,Fanley,Kevyn,Jayson,Hrwarr,Hrdruid,Zenet,Kozal,Wgwarr,Wghunt,Wgdruid,Wgmage,Anders,Argyll,Joel,Gunnar,Korban,Elrond,Keelor,Edward,Raiford,Jairund".split(",")
EXTRA = {"Edward": (1, 4, 0), "Raiford": (1, 2, 0), "Jairund": (1, 3, 0)}


def main(bots_tsv, gear_after, gear_lines, out):
    who = dict(EXTRA)
    for row in open(bots_tsv).read().splitlines()[1:]:
        name, race, cls, gender = row.split("\t")
        who[name] = (int(race), int(cls), int(gender))
    spec = {"Phillip": "Assassination", "Edward": "Subtlety"}
    for line in open(gear_after):
        if " L" in line and "/" in line and ":" in line:
            name, rest = line.split(" ", 1)
            spec[name] = rest.split(":")[0].split("/")[1].replace(" ", "")
    gear = {}
    for line in open(gear_lines):
        w = line.split()
        if len(w) != 8 or w[1] != "give":
            continue
        _, _, name, item, count, ctx, bonus, slot = w
        assert count == "1" and ctx == "0", line
        b = "/".join(x for x in bonus.split(";") if x and x != "-")
        gear.setdefault(name, []).append(f"{SLOTS[int(slot)]}=,id={item}" + (f",bonus_id={b}" if b else ""))

    o = ["# The item 1385 run 4 raid finder set (26 bots), built by make-raid26.py; see its docstring for each value's source.",
         "defaults", "  level 90", "  goal none", ""]
    for name in ORDER:
        race, cls, gender = who[name]
        o.append(f"bot {name} {RACES[race]} {'Female' if gender else 'Male'} {CLASSES[cls]} {spec[name]}")
        if name == "Phillip":
            o.append("  level 89")
        if name in gear:
            o.append("  gear")
            o += ["    " + s for s in gear[name]]
        elif name == "Edward":
            o.append("  gear provision dps raid")
        o.append("")
    open(out, "w").write("\n".join(o))


if __name__ == "__main__":
    main(*sys.argv[1:5])

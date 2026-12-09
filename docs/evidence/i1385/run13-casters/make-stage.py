#!/usr/bin/env python3
"""Write the run 13 stage files from the run 12 staging: the same 25 bots (race, class, spec, level 90) and the
run 12 `.bots give` gear (last line per bot and slot of gear-staging, gear-retry and gear-maddox), as `gear`
blocks. Talents are left to each bot, as in run 12."""
import pathlib, sys
here = pathlib.Path(__file__).resolve().parent
r12 = here.parent / "run12-health"
SLOTS = {0: "head", 1: "neck", 2: "shoulder", 3: "shirt", 4: "chest", 5: "waist", 6: "legs", 7: "feet", 8: "wrist",
         9: "hands", 10: "finger1", 11: "finger2", 12: "trinket1", 13: "trinket2", 14: "back", 15: "main_hand", 16: "off_hand"}
ROSTER = [  # name, race words, class, spec
    ("Halsey", "human male", "warrior", "protection"), ("Elrond", "nightelf male", "demonhunter", "vengeance"),
    ("Fanley", "human male", "paladin", "holy"), ("Jayson", "human male", "monk", "mistweaver"),
    ("Korban", "human male", "priest", "discipline"), ("Zenet", "dracthyr alliance male", "evoker", "preservation"),
    ("Agdem", "dwarf male", "shaman", "restoration"), ("Hrwarr", "haranir male", "warrior", "fury"),
    ("Wgwarr", "worgen male", "warrior", "arms"), ("Gunnar", "human male", "paladin", "retribution"),
    ("Benes", "human male", "paladin", "retribution"), ("Argyll", "dwarf male", "shaman", "elemental"),
    ("Keelor", "voidelf male", "mage", "frost"), ("Gregory", "human male", "hunter", "marksmanship"),
    ("Wgdruid", "worgen male", "druid", "balance"), ("Sarsam", "nightelf male", "druid", "balance"),
    ("Hrdruid", "haranir male", "druid", "balance"), ("Yves", "human male", "warlock", "affliction"),
    ("Joel", "human male", "warlock", "affliction"), ("Kevyn", "human male", "hunter", "beastmastery"),
    ("Maddox", "human male", "rogue", "outlaw"), ("Anders", "human male", "monk", "windwalker"),
    ("Kozal", "dracthyr alliance male", "evoker", "devastation"), ("Wgmage", "worgen male", "mage", "arcane"),
    ("Wghunt", "worgen male", "hunter", "survival"),
]
gear = {}
for f in ("gear-staging.lines", "gear-retry.lines", "gear-maddox.lines", "gear-maddox.retry.lines"):
    for line in (r12 / f).read_text().splitlines():
        p = line.split()
        if len(p) < 8 or p[:2] != [".bots", "give"]:
            continue
        bot, item, bonus, slot = p[2], p[3], p[6], int(p[7])
        bonus = "" if bonus == "-" else ",bonus_id=" + bonus.replace(";", "/")
        gear.setdefault(bot, {})[slot] = f"{SLOTS[slot]}=,id={item}{bonus}"

# The slots run 12 left empty (the core refused them: an off hand beside a two-hander, a second copy of a unique
# trinket); the stage file's validation refuses the whole file over them.
REFUSED = {("Jayson", 16), ("Korban", 16), ("Korban", 13), ("Agdem", 16), ("Wgwarr", 13), ("Anders", 16), ("Wghunt", 16)}
for bot, slot in REFUSED:
    gear.get(bot, {}).pop(slot, None)

def block(name, race, cls, spec, extra):
    out = [f"bot {name} {race} {cls} {spec} 90", "  gear"]
    out += [f"    {gear[name][s]}" for s in sorted(gear.get(name, {}))]
    return out + [f"  {e}" for e in extra]

def write(path, names, extra_fn, head):
    lines = list(head)
    for n, r, c, s in ROSTER:
        if n in names:
            lines += block(n, r, c, s, extra_fn(n)) + [""]
    path.write_text("\n".join(lines))
    print(path, sum(1 for n, *_ in ROSTER if n in names), "bots")

names = [r[0] for r in ROSTER]
write(here / "raid.stage", names, lambda n: ["goal raiding"],
      ["# Run 13 raid: the run 12 roster (docs/evidence/i1385/run12-health), level 90, the run 12 gear, own talents,",
       "# goal raiding: the bots queue wing 4 (Bot.Raid.DungeonId 3319) through the raid finder themselves.", ""])
casters = ["Kozal", "Yves", "Sarsam", "Wgmage"]
# Raider's Training Dummy 31146, spawn 850240 (map 0, -8716.3 361.7 101.1).
spots = {"Kozal": "-8722 352 101.2", "Yves": "-8728 356 101.2", "Sarsam": "-8724 345 101.2", "Wgmage": "-8730 350 101.2"}
write(here / "dummy.stage", casters, lambda n: [f"at 0 {spots[n]}", "goal none", f".bots target {n} victim spawn 850240"],
      ["# Run 13 single-mechanic check: the four caster bots of the raid, run 12 gear, at the Raider's Training Dummy.", ""])

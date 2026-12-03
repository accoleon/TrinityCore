#!/usr/bin/env python3
"""Check the bots' equipped items from an item_instance dump against the client data, independently of
`.bots gear`: each bonus list is mapped to its ItemBonusListGroupEntry (group, SequenceValue), the item level
is read from the ItemScalingConfig its ITEM_BONUS_SCALING_CONFIG_AND_REQ_LEVEL (49) bonus names, PvP is the
ITEM_BONUS_PVP_ITEM_LEVEL_BASE (43) / PVP_ITEM_LEVEL_INCREMENT (36) bonus, and the primary stat is the
ItemSparse StatModifierBonusStat set.

usage: verify-equipped.py DUMP.tsv  (columns: name slot itemEntry context bonusListIDs)
"""
import json
import subprocess
import sys
from collections import defaultdict
from functools import lru_cache

W = "/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2"
SLOTS = ["head", "neck", "shoulders", "body", "chest", "waist", "legs", "feet", "wrists", "hands",
         "finger1", "finger2", "trinket1", "trinket2", "back", "mainhand", "offhand", "ranged", "tabard"]
# ItemModType: AGILITY 3, STRENGTH 4, INTELLECT 5, AGI_STR_INT 71, AGI_STR 72, AGI_INT 73, STR_INT 74
PRIMARY = {"str": {4, 71, 72, 74}, "int": {5, 71, 73, 74}, "agi": {3, 71, 72, 73}}
# The Q* bots' specs (parties.sh): tanks Protection Warrior, mages Frost, every healer an intellect spec.
def spec_stat(name):
    return "str" if name.endswith("tank") else "int"


def wowdb2(*args):
    out = subprocess.run([W, "--json", *args], capture_output=True, text=True, check=True).stdout
    return json.loads(out)


@lru_cache(None)
def sparse(item):
    return wowdb2("get", "ItemSparse", "--id", str(item))


@lru_cache(None)
def bonuses(list_id):
    return wowdb2("find", "ItemBonus", "--where", f"ParentItemBonusListID={list_id}")


@lru_cache(None)
def group_entry(list_id):
    rows = wowdb2("find", "ItemBonusListGroupEntry", "--where", f"ItemBonusListID={list_id}")
    return rows[0] if rows else None


@lru_cache(None)
def scaling(cfg):
    return wowdb2("get", "ItemScalingConfig", "--id", str(cfg))


@lru_cache(None)
def lowest_sequence(group):
    rows = wowdb2("find", "ItemBonusListGroupEntry", "--where", f"ItemBonusListGroupID={group}")
    return min(r["SequenceValue"] for r in rows)


def main(path):
    per_bot = defaultdict(list)
    fails = []
    for line in open(path):
        cols = line.rstrip("\n").split("\t")
        if len(cols) < 5 or cols[0] == "name":
            continue
        name, slot, item, context, lists = cols[0], int(cols[1]), int(cols[2]), cols[3], cols[4].split()
        sp = sparse(item)
        groups, ilvl, pvp = [], None, False
        for l in lists:
            g = group_entry(int(l))
            if g:
                groups.append((g["ItemBonusListGroupID"], g["SequenceValue"], lowest_sequence(g["ItemBonusListGroupID"])))
            for b in bonuses(int(l)):
                if b.get("Type") == 49:
                    ilvl = scaling(b["Value1"])["ItemLevel"]
                if b.get("Type") in (36, 43):
                    pvp = True
        stats = {sp.get(f"StatModifierBonusStat{i}") for i in range(1, 11)}
        has_primary = bool(stats & PRIMARY[spec_stat(name)])
        wrong_primary = any(stats & PRIMARY[k] for k in PRIMARY if k != spec_stat(name)) and not has_primary
        per_bot[name].append(ilvl or 0)
        gtxt = ",".join(f"{g}/{s}(min {m})" for g, s, m in groups) or "-"
        print(f"{name}\t{SLOTS[slot]}\t{item}\t{sp['Display']}\tctx={context}\tgroup/seq={gtxt}\tilvl={ilvl}"
              f"\tpvp={int(pvp)}\tprimary={'yes' if has_primary else ('WRONG' if wrong_primary else 'none')}")
        if not groups or any(g != 616 or s != m for g, s, m in groups):
            fails.append(f"{name} {SLOTS[slot]} {item}: group/seq {gtxt}")
        if ilvl != 292:
            fails.append(f"{name} {SLOTS[slot]} {item}: ilvl {ilvl}")
        if pvp or "Gladiator" in sp["Display"] or "Aspirant" in sp["Display"]:
            fails.append(f"{name} {SLOTS[slot]} {item}: PvP")
        if wrong_primary:
            fails.append(f"{name} {SLOTS[slot]} {item}: other primary stat")
    print()
    for name, levels in sorted(per_bot.items()):
        print(f"SUMMARY {name}: {len(levels)} slot(s), avg ilvl {sum(levels) / len(levels):.1f}, min {min(levels)}")
    print(f"BOTS {len(per_bot)}  ITEMS {sum(len(v) for v in per_bot.values())}  FAILS {len(fails)}")
    for f in fails:
        print("FAIL", f)
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))

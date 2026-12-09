#!/usr/bin/env python3
"""Writes the world migration that sets every Venomous Abyss creature's health to the retail value per difficulty.

targets.tsv (targets.py) gives the retail value per (our entry, DifficultyID). The health the core builds is
ceil(ExpectedStat(CreatureHealth, level 90) x the content tuning's ExpectedStatMods x HealthModifier); every
creature here is level 90 (ContentTuning MinLevel = MaxLevel = 90, LevelScalingDelta 0) of a class whose
ExpectedStatMod CreatureHealthMod is 1 (warrior, paladin, rogue), so the per-unit base depends on the
difficulty's ContentTuningID only. Normal and Heroic targets are the 10-player base: the core multiplies by
the group-size factor.
"""
import csv
import sys
from collections import defaultdict

import numpy as np

TARGETS, OUT = sys.argv[1], sys.argv[2]
f32 = np.float32
EXPECTED_HEALTH_90 = f32(141482.015625)  # ExpectedStat Lvl 90 ExpansionID -2
# DifficultyID -> (MapDifficulty ContentTuningID, ContentTuningXExpected CreatureHealthMods in DB2 order)
TUNING = {
    14: (7359, [0.9200000166893005, 1.7280000448226929, 1.100000023841858, 1.0800000429153442, 1.0399999618530273]),
    15: (7363, [1.0, 2.0179998874664307, 1.100000023841858, 1.0800000429153442, 1.0399999618530273]),
    16: (7362, [2.315999984741211, 2.2960000038146973, 1.100000023841858, 1.0800000429153442, 1.0399999618530273]),
    17: (7360, [0.7940000295639038, 1.5269999504089355, 1.0800000429153442]),
}
NAMES = {14: "Normal", 15: "Heroic", 16: "Mythic", 17: "Raid Finder"}


def base(diff):
    mod = f32(1.0)
    for m in TUNING[diff][1]:
        mod = f32(mod * f32(m))
    return float(f32(EXPECTED_HEALTH_90 * mod))


targets = defaultdict(dict)
names = {}
for r in csv.DictReader(open(TARGETS), delimiter="\t"):
    targets[int(r["difficulty_id"])][int(r["our_entry"])] = int(r["target"])
    names[int(r["our_entry"])] = r["name"]

cols_head = ("`Entry`, `DifficultyID`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `ContentTuningID`,\n"
             "    `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`,\n"
             "    `TypeFlags2`, `TypeFlags3`, `LootID`, `PickPocketLootID`, `SkinLootID`, `GoldMin`, `GoldMax`, `StaticFlags1`, `StaticFlags2`,\n"
             "    `StaticFlags3`, `StaticFlags4`, `StaticFlags5`, `StaticFlags6`, `StaticFlags7`, `StaticFlags8`, `VerifiedBuild`")
lines = [
    "-- The Venomous Abyss (map 3004): every creature with a retail health reading (Warcraft Logs) at the retail health of",
    "-- each difficulty. Each row copies the creature's DifficultyID 0 row; HealthModifier = retail health / the expected",
    "-- creature health per HealthModifier unit at level 90 under that difficulty's content tuning, and ContentTuningID",
    "-- carries the map difficulty's tuning (MapDifficulty 6202-6205), which the creature used through the fallback before",
    "-- it had its own row (Creature::ApplyLevelScaling). Normal and Heroic hold the 10-player health: the instance scales",
    "-- it by the players inside (InstanceMap::GetGroupSizeHealthFactor). Raid Finder and Mythic hold the fixed-size health.",
    "-- A creature without a reading at a difficulty keeps the row it had. Supersedes the raid finder boss rows of",
    "-- 2026_12_08_29_world_venomous_abyss_raid_finder_boss_health.sql.",
]
for diff in (17, 14, 15, 16):
    ct, _ = TUNING[diff]
    b = base(diff)
    entries = sorted(targets[diff])
    ids = ", ".join(map(str, entries))
    cases = "\n".join(f"        WHEN {e} THEN {(targets[diff][e] - 0.5) / b:.9g} -- {names[e].replace(chr(39), "")} {targets[diff][e]}" for e in entries)
    lines += [
        "",
        f"-- {NAMES[diff]} (DifficultyID {diff}, ContentTuningID {ct}): {b:.4f} health per HealthModifier unit.",
        f"DELETE FROM `creature_template_difficulty` WHERE `DifficultyID` = {diff} AND `Entry` IN ({ids});",
        f"INSERT INTO `creature_template_difficulty` ({cols_head})",
        f"SELECT d.`Entry`, {diff}, d.`LevelScalingDeltaMin`, d.`LevelScalingDeltaMax`, {ct},",
        "    d.`HealthScalingExpansion`,",
        "    CASE d.`Entry`",
        cases,
        "    END,",
        "    d.`ManaModifier`, d.`ArmorModifier`, d.`DamageModifier`, d.`CreatureDifficultyID`, d.`TypeFlags`,",
        "    d.`TypeFlags2`, d.`TypeFlags3`, d.`LootID`, d.`PickPocketLootID`, d.`SkinLootID`, d.`GoldMin`, d.`GoldMax`, d.`StaticFlags1`, d.`StaticFlags2`,",
        "    d.`StaticFlags3`, d.`StaticFlags4`, d.`StaticFlags5`, d.`StaticFlags6`, d.`StaticFlags7`, d.`StaticFlags8`, d.`VerifiedBuild`",
        "  FROM `creature_template_difficulty` d",
        f" WHERE d.`DifficultyID` = 0 AND d.`Entry` IN ({ids});",
    ]
    print(f"{NAMES[diff]}: base {b:.4f}, {len(entries)} creatures", file=sys.stderr)
open(OUT, "w").write("\n".join(lines) + "\n")

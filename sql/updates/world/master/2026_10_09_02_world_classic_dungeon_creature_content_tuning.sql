-- Roadmap item 429: Deadmines (map 36), Scarlet Halls (map 1001) and Scholomance (map 1007)
-- normal-dungeon creatures carry a fixed max-level content tuning for difficulty 1, so the
-- Dungeon Finder seats a party against creatures far above the band the finder advertises (the
-- client draws "Level ??" and the creatures hit with their fixed-level damage).
--
-- Mechanism (observed live with `.bots scaling Nolen Trailbot 48229` in map 36, Deadmines,
-- rev 3ce6259418+):
--     Creature 'Kobold Digger' (entry 48229): spawn level 35, content tuning 1199
--       spawn tuning 1199 -> viewer tuning 1958, band [93..93] -> level 93 for a Chromie-Time
--       viewer (CONFIG_EXPANSION 11, MAX_LEVEL 90 + 3); with EMPTY viewer flags the base row is
--       level 35. LFGDungeons id 6 advertises ContentTuning 202, which redirects under bit 0 to
--       1902 {MinLevel 7, MaxLevel 81} - i.e. a level-16 viewer gets level 16, not 93.
--     Creature 'Scarlet Scholar' (Scarlet Halls, map 1001): tuning 1185; its LFG tuning is 210
--       -> 1903 {10, 81}.
--     Creature 'Scholomance Acolyte' (Scholomance, map 1007): tuning 1187; its LFG tuning is 212
--       -> 1905 {15, 81}.
--
-- `Creature::ApplyLevelScaling` (Creature.cpp) resolves the tuning from the creature's own
-- `creature_template_difficulty` row for the map's difficulty before it ever looks at the map's
-- `MapDifficulty`; `GetLevelForTarget` then clamps the *viewer's* level into that band. The three
-- tunings above are fixed (MinLevel = MaxLevel = the expansion cap) and the LFG band the player
-- is promised lives only on the LFGDungeons row, not on the creature.
--
-- The audit behind this file (`tools/dungeon-scout/dungeon-scout tuning`) found only these three
-- dungeons with a real mismatch - by spawn percent, holidays excluded: Scholomance 360/381 (94.5%)
-- on CT 1187, Scarlet Halls 153/207 (73.9%) on CT 1185, Deadmines 186/420 (44.3%) on CT 1199.
--
-- Difficulty 2 (Heroic) has no row of its own for most of these creatures and reaches the tuning
-- through `DifficultyEntry(2)->FallbackDifficultyID = 1`. The tuning of the difficulty-1 row is
-- therefore materialized as an explicit difficulty-2 row first, so Heroic keeps exactly the values
-- it resolves before this file runs (1199/1185/1187) and only Normal changes. Idempotent: the
-- INSERT is IGNORE-keyed on the (Entry, DifficultyID) primary key and the UPDATE no longer matches
-- once it has run.
--
-- Not touched: `creature_template_difficulty` rows for DIFFICULTY_NONE (0) and magic-tuner rows
-- (81/1279) whose bands already scale to the viewer.

INSERT IGNORE INTO `creature_template_difficulty`
    (`Entry`, `DifficultyID`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `ContentTuningID`, `HealthScalingExpansion`,
     `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `TypeFlags3`,
     `LootID`, `PickPocketLootID`, `SkinLootID`, `GoldMin`, `GoldMax`,
     `StaticFlags1`, `StaticFlags2`, `StaticFlags3`, `StaticFlags4`, `StaticFlags5`, `StaticFlags6`, `StaticFlags7`, `StaticFlags8`,
     `VerifiedBuild`)
SELECT d.`Entry`, 2, d.`LevelScalingDeltaMin`, d.`LevelScalingDeltaMax`, d.`ContentTuningID`, d.`HealthScalingExpansion`,
       d.`HealthModifier`, d.`ManaModifier`, d.`ArmorModifier`, d.`DamageModifier`, d.`CreatureDifficultyID`, d.`TypeFlags`, d.`TypeFlags2`, d.`TypeFlags3`,
       d.`LootID`, d.`PickPocketLootID`, d.`SkinLootID`, d.`GoldMin`, d.`GoldMax`,
       d.`StaticFlags1`, d.`StaticFlags2`, d.`StaticFlags3`, d.`StaticFlags4`, d.`StaticFlags5`, d.`StaticFlags6`, d.`StaticFlags7`, d.`StaticFlags8`,
       d.`VerifiedBuild`
FROM `creature_template_difficulty` d
JOIN `creature` c ON c.`id` = d.`Entry`
WHERE c.`map` IN (36, 1001, 1007)
  AND d.`DifficultyID` = 1
  AND d.`ContentTuningID` IN (1199, 1185, 1187);

UPDATE `creature_template_difficulty` d
JOIN `creature` c ON c.`id` = d.`Entry`
SET d.`ContentTuningID` = CASE c.`map` WHEN 36 THEN 202 WHEN 1001 THEN 210 WHEN 1007 THEN 212 END
WHERE c.`map` IN (36, 1001, 1007)
  AND d.`DifficultyID` = 1
  AND d.`ContentTuningID` IN (1199, 1185, 1187);

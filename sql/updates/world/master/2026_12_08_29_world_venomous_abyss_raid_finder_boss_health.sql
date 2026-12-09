-- The Venomous Abyss, The Tomb of Ula'tek raid finder (DifficultyID 17): boss health at the retail raid finder values.
-- Each row copies the creature's DifficultyID 0 row; HealthModifier is scaled to the retail max health
-- (Zul'jan 132,120,576, Hex Lord Malacrass 109,720,810, Ula'tek and Gore Rattle about 394,000,000) and
-- ContentTuningID carries the raid finder map difficulty's tuning (MapDifficulty 6205, ContentTuningID 7360),
-- which the creature used through the fallback before it had its own row (Creature::ApplyLevelScaling).
DELETE FROM `creature_template_difficulty` WHERE `DifficultyID` = 17 AND `Entry` IN (257911, 259854, 268956, 259555);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `ContentTuningID`,
    `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`,
    `TypeFlags2`, `TypeFlags3`, `LootID`, `PickPocketLootID`, `SkinLootID`, `GoldMin`, `GoldMax`, `StaticFlags1`, `StaticFlags2`,
    `StaticFlags3`, `StaticFlags4`, `StaticFlags5`, `StaticFlags6`, `StaticFlags7`, `StaticFlags8`, `VerifiedBuild`)
SELECT d.`Entry`, 17, d.`LevelScalingDeltaMin`, d.`LevelScalingDeltaMax`, 7360,
    d.`HealthScalingExpansion`,
    CASE d.`Entry` WHEN 257911 THEN 713.16 WHEN 259854 THEN 592.25 ELSE 2125.63 END,
    d.`ManaModifier`, d.`ArmorModifier`, d.`DamageModifier`, d.`CreatureDifficultyID`, d.`TypeFlags`,
    d.`TypeFlags2`, d.`TypeFlags3`, d.`LootID`, d.`PickPocketLootID`, d.`SkinLootID`, d.`GoldMin`, d.`GoldMax`, d.`StaticFlags1`, d.`StaticFlags2`,
    d.`StaticFlags3`, d.`StaticFlags4`, d.`StaticFlags5`, d.`StaticFlags6`, d.`StaticFlags7`, d.`StaticFlags8`, d.`VerifiedBuild`
  FROM `creature_template_difficulty` d
 WHERE d.`DifficultyID` = 0 AND d.`Entry` IN (257911, 259854, 268956, 259555);

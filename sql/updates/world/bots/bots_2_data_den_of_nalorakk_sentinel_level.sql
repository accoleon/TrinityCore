-- Sentinel of Winter 244100 is two levels above the player, as The Hoardmonger 241812 and Nalorakk 246404 are
-- (LevelScalingDelta 2 on their rows): retail players are never missed by it.
-- Mythic (23) and Mythic Keystone (8). Its health and damage do not change: the ExpectedStat rows of levels 90 and 92
-- are equal and creature_classlevelstats gives class 4 no attack power or mana at either level.

DELETE FROM `creature_template_difficulty` WHERE `Entry`=244100 AND `DifficultyID` IN (8, 23);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `LevelScalingDeltaMin`, `LevelScalingDeltaMax`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `TypeFlags2`, `LootID`) VALUES
(244100, 8, 2, 2, 31.5, 5.6, 323528, 2097256, 128, 244100),
(244100, 23, 2, 2, 31.5, 5.6, 323528, 2097256, 128, 244100);

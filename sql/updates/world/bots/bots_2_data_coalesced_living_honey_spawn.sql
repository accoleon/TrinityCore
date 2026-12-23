-- Hostile, level-scaled quest creature with a wandering spawn so its drop can be looted.

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000, `unit_flags2`=2048 WHERE `entry`=217833;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=217833;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(217833, 0, 2677, 10, 0.375, 0.1, 267326, 2147483720, 217833);

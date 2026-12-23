-- 36140 Prince Liam Greymane (Duskhaven, 14336 ender, 14347 starter/ender): the Forsaken Invaders around his
-- post killed him and his 2 h respawn left both quests without an ender.
-- CREATURE_STATIC_FLAG_UNKILLABLE (0x8) and the AI that keeps creature damage off him.

UPDATE `creature_template` SET `ScriptName`='npc_prince_liam_greymane_duskhaven' WHERE `entry`=36140;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=36140;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `StaticFlags1`, `StaticFlags3`, `VerifiedBuild`) VALUES
(36140, 0, 78, 3, 10, 44088, 8, 524296, 262144, 42010),
(36140, 1, 78, 3, 10, 44088, 8, 524296, 262144, 45745);

-- Lightning Strike: the CreatureDifficulty row's flags (NoXP, NoLoot, ImmunePC, ImmuneNPC, Uninteractible; No Name Plate;
-- Client Local Creature) and the unit flags they stand for, so the hanging lightning visual is no target

UPDATE `creature_template` SET `faction`=14, `unit_flags`=33555200 WHERE `entry`=192958;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=192958;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `CreatureDifficultyID`, `StaticFlags1`, `StaticFlags3`, `StaticFlags5`, `VerifiedBuild`) VALUES
(192958, 0, 2351, 9, 221174, 614, 8192, 16777216, 46658),
(192958, 1, 2351, 9, 221174, 614, 8192, 16777216, 47187);

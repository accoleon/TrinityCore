-- Hostile, level-scaled creatures of the mine's quest objectives, with their spawns; the talk-to creature
-- stays friendly and needs no npcflag (the bot's talk credit is TalkedToCreature).

DELETE FROM `creature` WHERE `guid` IN (99816601, 99816602, 99816603, 99816604, 99816605, 99816606, 99816607, 99816608, 99816609, 99816610, 99816611, 99816612);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99816601, 217624, 2552, 959.4, -1294.36, 56.7, 3.2, 60),
(99816602, 217624, 2552, 925.21, -1311.45, 57.9, 3.2, 60),
(99816603, 217624, 2552, 918.94, -1305.47, 57.08, 3.2, 60),
(99816604, 219218, 2552, 913.81, -1294.36, 56.9, 3.2, 300),
(99816605, 217963, 2552, 959.4, -1294.36, 56.7, 3.2, 60),
(99816606, 217963, 2552, 925.21, -1311.45, 57.9, 3.2, 60),
(99816607, 217963, 2552, 856.83, -1345.63, 39.1, 3.2, 60),
(99816608, 217963, 2552, 840.88, -1321.7, 39.2, 3.2, 60),
(99816609, 218423, 2552, 959.4, -1294.36, 56.7, 3.2, 60),
(99816610, 218423, 2552, 902.42, -1294.36, 56.9, 3.2, 60),
(99816611, 218423, 2552, 856.83, -1345.63, 39.1, 3.2, 60),
(99816612, 218423, 2552, 840.88, -1321.7, 39.2, 3.2, 60);

UPDATE `creature_template` SET `faction`=14, `BaseAttackTime`=2000, `unit_flags2`=2048 WHERE `entry`=217624;

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (217624, 217963, 218423);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `CreatureDifficultyID`, `TypeFlags`, `LootID`) VALUES
(217624, 0, 2797, 10, 2.5, 267117, 2147483720, 0),
(217963, 0, 2797, 10, 2, 267458, 256, 217963),
(218423, 0, 2797, 10, 1, 267929, 0, 218423);

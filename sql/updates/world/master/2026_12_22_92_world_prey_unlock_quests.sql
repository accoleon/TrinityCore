-- The quests that unlock Prey: (95114) 92926 -> 92945 -> 93043 -> 93086 -> 92177.

-- Order of the chain. 95114 only leads to Astalor: 92926 is offered without it.
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(92926, 0),
(92945, 92926),
(93043, 92945),
(93086, 93043),
(92177, 93086)
ON DUPLICATE KEY UPDATE `PrevQuestID` = VALUES(`PrevQuestID`);
INSERT INTO `quest_template_addon` (`ID`, `BreadcrumbForQuestId`) VALUES
(95114, 92926)
ON DUPLICATE KEY UPDATE `BreadcrumbForQuestId` = VALUES(`BreadcrumbForQuestId`);

DELETE FROM `creature_queststarter` WHERE `id` = 246231 AND `quest` = 92177;
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES (246231, 92177, 0);

-- Image of Astalor Bloodsworn in Silvermoon City, at the guide's point (height estimated from the floor there).
DELETE FROM `creature` WHERE `guid` = 99837801;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99837801, 259865, 0, 0, 0, '0', 0, 0, 0, -1, 0, 0, 8442.36, -4672.6, 38.94, 1.5, 300, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0);

-- The study objects and the cage on the floor of Astalor's house in Eversong Woods. The guide's points for the
-- Coalescing Anguish and the cage lie past the floor the server knows; both stand at its edge (estimated).
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99837801 AND 99837806;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99837801, 602732, 0, 0, 0, '0', 0, 0, 0, -1, 9508.0, -3894.16, 57.05, 1.5708, 0, 0, 0.707107, 0.707107, 120, 255, 1, '', NULL, 0),
(99837802, 587078, 0, 0, 0, '0', 0, 0, 0, -1, 9505.4, -3897.6, 57.05, 1.5708, 0, 0, 0.707107, 0.707107, 120, 255, 1, '', NULL, 0),
(99837803, 584755, 0, 0, 0, '0', 0, 0, 0, -1, 9509.3, -3897.93, 57.06, 1.5708, 0, 0, 0.707107, 0.707107, 120, 255, 1, '', NULL, 0),
(99837804, 584775, 0, 0, 0, '0', 0, 0, 0, -1, 9512.0, -3897.0, 57.06, 1.5708, 0, 0, 0.707107, 0.707107, 120, 255, 1, '', NULL, 0),
(99837805, 584756, 0, 0, 0, '0', 0, 0, 0, -1, 9518.0, -3897.0, 57.06, 3.1416, 0, 0, 1, 0, 120, 255, 1, '', NULL, 0),
(99837806, 584776, 0, 0, 0, '0', 0, 0, 0, -1, 9514.0, -3896.0, 57.06, 3.1416, 0, 0, 1, 0, 120, 255, 1, '', NULL, 0);

UPDATE `gameobject_template` SET `ScriptName` = 'go_prey_unlock_object' WHERE `entry` IN (602732, 587078, 584755, 584775, 584756, 584776);

-- Each object is seen only by a player who needs it (object type 8 = gameobject).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 8 AND `SourceEntry` IN (602732, 587078, 584755, 584775, 584756, 584776);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(32, 8, 602732, 0, 0, 9, 0, 92945, 0, 0, 0, 0, 0, '', 'Crystalline Vessel - on The Power of Anguish'),
(32, 8, 587078, 0, 0, 9, 0, 92945, 0, 0, 0, 0, 0, '', 'First trap - on The Power of Anguish'),
(32, 8, 584755, 0, 0, 9, 0, 92945, 0, 0, 0, 0, 0, '', 'Second trap - on The Power of Anguish'),
(32, 8, 584775, 0, 0, 9, 0, 92945, 0, 0, 0, 0, 0, '', 'Remnant of Anguish - on The Power of Anguish'),
(32, 8, 584756, 0, 0, 9, 0, 92945, 0, 0, 0, 0, 0, '', 'Coalescing Anguish - on The Power of Anguish'),
(32, 8, 584756, 0, 0, 48, 0, 465851, 0, 1, 0, 0, 0, '', 'Coalescing Anguish - after the Remnant is studied'),
(32, 8, 584776, 0, 0, 9, 0, 93043, 0, 0, 0, 0, 0, '', 'Bloodsworn Cage - on When Predator Becomes Prey');

-- The Gnarldin from the cage fights (level scaling taken from the quest; estimated).
UPDATE `creature_template` SET `faction` = 14, `ScriptName` = 'npc_prey_captured_gnarldin' WHERE `entry` = 253598;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 3321 WHERE `Entry` = 253598 AND `DifficultyID` = 0;

-- Astalor's lines during the study (client broadcast texts; which click says which line is estimated).
DELETE FROM `creature_text` WHERE `CreatureID` = 253513;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(253513, 0, 0, 'The crystal reacts favorably to your touch. Duly noted.', 12, 0, 100, 0, 0, 0, 306406, 0, 'Astalor Bloodsworn - Crystalline Vessel'),
(253513, 1, 0, 'A skilled hunter is capable of disarming any trap placed before them.', 12, 0, 100, 0, 0, 0, 306408, 0, 'Astalor Bloodsworn - first trap'),
(253513, 2, 0, 'A hasty hunter is oft bitten...', 12, 0, 100, 0, 0, 0, 306410, 0, 'Astalor Bloodsworn - second trap'),
(253513, 3, 0, 'I knew you could handle yourself, but that was truly delightful to watch.', 12, 0, 100, 0, 0, 0, 306412, 0, 'Astalor Bloodsworn - Captured Gnarldin killed');

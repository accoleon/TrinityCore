-- The quests that unlock Prey: (95114) 92926 -> 92945 -> 93043 -> 93086 -> 92177.
-- Order of the chain. 95114 only leads to Astalor: 92926 is offered without it.
-- Image of Astalor Bloodsworn in Silvermoon City, at the guide's point (height estimated from the floor there).
-- The study objects and the cage on the floor of Astalor's house in Eversong Woods. The guide's points for the
-- Coalescing Anguish and the cage lie past the floor the server knows; both stand at its edge (estimated).
-- Each object is seen only by a player who needs it (object type 8 = gameobject).
-- The Gnarldin from the cage fights (level scaling taken from the quest; estimated).
-- Astalor's lines during the study (client broadcast texts; which click says which line is estimated).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=32 AND `SourceGroup`=8 AND `SourceEntry` IN (584755, 584756, 584775, 584776, 587078, 602732);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(32, 8, 584755, 0, 0, 9, 0, 92945, 0, 0, '', 'Second trap - on The Power of Anguish'),
(32, 8, 584756, 0, 0, 9, 0, 92945, 0, 0, '', 'Coalescing Anguish - on The Power of Anguish'),
(32, 8, 584756, 0, 0, 48, 0, 465851, 0, 1, '', 'Coalescing Anguish - after the Remnant is studied'),
(32, 8, 584775, 0, 0, 9, 0, 92945, 0, 0, '', 'Remnant of Anguish - on The Power of Anguish'),
(32, 8, 584776, 0, 0, 9, 0, 93043, 0, 0, '', 'Bloodsworn Cage - on When Predator Becomes Prey'),
(32, 8, 587078, 0, 0, 9, 0, 92945, 0, 0, '', 'First trap - on The Power of Anguish'),
(32, 8, 602732, 0, 0, 9, 0, 92945, 0, 0, '', 'Crystalline Vessel - on The Power of Anguish');

DELETE FROM `creature` WHERE `guid`=99837801;
INSERT INTO `creature` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99837801, 259865, 8442.36, -4672.6, 38.94, 1.5, 300);

DELETE FROM `creature_queststarter` WHERE `id`=246231 AND `quest`=92177;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(246231, 92177);

UPDATE `creature_template` SET `faction`=14, `ScriptName`='npc_prey_captured_gnarldin' WHERE `entry`=253598;

DELETE FROM `creature_template_difficulty` WHERE `Entry`=253598;
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `CreatureDifficultyID`) VALUES
(253598, 0, 3321, 11, 334483);

DELETE FROM `creature_text` WHERE `CreatureID`=253513;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `comment`) VALUES
(253513, 0, 0, 'The crystal reacts favorably to your touch. Duly noted.', 12, 100, 306406, 'Astalor Bloodsworn - Crystalline Vessel'),
(253513, 1, 0, 'A skilled hunter is capable of disarming any trap placed before them.', 12, 100, 306408, 'Astalor Bloodsworn - first trap'),
(253513, 2, 0, 'A hasty hunter is oft bitten...', 12, 100, 306410, 'Astalor Bloodsworn - second trap'),
(253513, 3, 0, 'I knew you could handle yourself, but that was truly delightful to watch.', 12, 100, 306412, 'Astalor Bloodsworn - Captured Gnarldin killed');

DELETE FROM `gameobject` WHERE `guid` IN (99837801, 99837802, 99837803, 99837804, 99837805, 99837806);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99837801, 602732, 9508, -3894.16, 57.05, 1.5708, 0.707107, 0.707107, 120, 255, 1),
(99837802, 587078, 9505.4, -3897.6, 57.05, 1.5708, 0.707107, 0.707107, 120, 255, 1),
(99837803, 584755, 9509.3, -3897.93, 57.06, 1.5708, 0.707107, 0.707107, 120, 255, 1),
(99837804, 584775, 9512, -3897, 57.06, 1.5708, 0.707107, 0.707107, 120, 255, 1),
(99837805, 584756, 9518, -3897, 57.06, 3.1416, 1, 0, 120, 255, 1),
(99837806, 584776, 9514, -3896, 57.06, 3.1416, 1, 0, 120, 255, 1);

UPDATE `gameobject_template` SET `ScriptName`='go_prey_unlock_object' WHERE `entry` IN (584755, 584756, 584775, 584776, 587078, 602732);

DELETE FROM `quest_template_addon` WHERE `ID` IN (92177, 92926, 92945, 93043, 93086, 95114);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `BreadcrumbForQuestId`) VALUES
(92177, 93086, 0),
(92926, 0, 0),
(92945, 92926, 0),
(93043, 92945, 0),
(93086, 93043, 0),
(95114, 0, 92926);

-- The braziers of the Path of Huln.
-- 39578: a brazier (250994) before Spiritwalker Ebonhorn shows the Vision of Deathwing; its spell gives the credit.
-- 39577: lighting the brazier 251031 starts the vision's fight: Ebyssian (108199) credits the players around him after 29 s
-- (Huln defended) and Ebyssian (96270) after 11.5 s more (Ebonhorn heard). The times are the length of the retail dialogue;
-- the attackers are the Obsidian Reclaimers standing there. The brazier's place is a reconstruction.

DELETE FROM `gameobject` WHERE `guid` IN (99572050);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99572050, 250994, 1220, '0', 3431, 4300, 704.2, 0, 0.0, 1.0, 30, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=251031;
-- The objectives are sequenced, so the two credits also repeat for the players standing there: one whose vision was cut short (a
-- logout, a server restart) finishes it by coming back.
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry` IN (108199, 96270);

DELETE FROM `smart_scripts` WHERE `source_type`=1 AND `entryorguid` IN (251031);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(251031, 1, 0, 0, 64, 0, 0, 0, 0, 0, 45, 1, 1, 19, 108199, 100, 'Highmountain Brazier - On use - Start the vision at Ebyssian');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (108199, 96270);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(108199, 0, 0, 0, 38, 1, 1, 42000, 42000, 0, 80, 10819900, 0, 1, 0, 0, 'Ebyssian - On data set - Run the vision'),
(108199, 0, 1, 0, 1, 60000, 60000, 60000, 60000, 0, 33, 108199, 0, 18, 30, 0, 'Ebyssian - Every 60 s out of combat - Quest credit: Defend Huln'),
(96270, 0, 0, 0, 1, 30000, 30000, 30000, 30000, 0, 33, 96270, 0, 18, 30, 0, 'Ebyssian - Every 30 s out of combat - Quest credit: Listen to Ebonhorn');

DELETE FROM `smart_scripts` WHERE `source_type`=9 AND `entryorguid` IN (10819900);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(10819900, 9, 0, 0, 0, 29000, 29000, 0, 0, 0, 33, 108199, 0, 18, 50, 0, 'Ebyssian - Action list - Quest credit: Defend Huln'),
(10819900, 9, 1, 0, 0, 11500, 11500, 0, 0, 0, 33, 96270, 0, 18, 50, 0, 'Ebyssian - Action list - Quest credit: Listen to Ebonhorn');

-- The Vision of Deathwing (97056) stands on a ledge over its chamber with no way down on foot: it leaps to the floor when it is
-- attacked. The leap is a reconstruction.
DELETE FROM `creature` WHERE `guid`=99572014;
UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=97056;

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (97056, -99146594);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `target_x`, `target_y`, `target_z`, `comment`) VALUES
(-99146594, 0, 0, 0, 4, 0, 0, 0, 0, 0, 97, 20, 5, 8, 0, 0, 3426.3, 4253.6, 704.1, 'Vision of Deathwing - On aggro - Jump to the chamber floor');

-- Group Effort (78538): the Work Orders (item 213271, spell 434156) are handed to the Unbound Workers (222539) around the Coreway in
-- Dornogal. The places are the points of the quest's area and of the leveling guides, on the floor of the map; the number of workers and
-- their return after 20 s are estimates.
DELETE FROM `creature` WHERE `guid` BETWEEN 99402330 AND 99402343;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99402330, 222539, 2552, '0', 2446, -2402, 163.05, 1.32, 20),
(99402331, 222539, 2552, '0', 2548, -2347, 163.60, 2.70, 20),
(99402332, 222539, 2552, '0', 2565, -2319, 164.05, 3.05, 20),
(99402333, 222539, 2552, '0', 2568, -2268, 163.05, 3.55, 20),
(99402334, 222539, 2552, '0', 2542, -2239, 163.05, 3.92, 20),
(99402335, 222539, 2552, '0', 2490, -2224, 163.35, 4.48, 20),
(99402336, 222539, 2552, '0', 2452, -2213, 163.30, 4.90, 20),
(99402337, 222539, 2552, '0', 2381, -2229, 162.80, 5.54, 20),
(99402338, 222539, 2552, '0', 2361, -2351, 163.00, 0.36, 20),
(99402339, 222539, 2552, '0', 2479, -2410, 163.05, 1.66, 20),
(99402340, 222539, 2552, '0', 2552, -2342, 163.90, 2.77, 20),
(99402341, 222539, 2552, '0', 2540, -2290, 164.50, 3.42, 20),
(99402342, 222539, 2552, '0', 2520, -2257, 163.40, 3.96, 20),
(99402343, 222539, 2552, '0', 2568, -2262, 163.15, 3.60, 20);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 434156;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`) VALUES
(13, 1, 434156, 31, 3, 222539, 'Work Orders - Effect 0 hits Unbound Workers');

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 222539;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 222539 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(222539, 0, 0, 1, 8, 434156, 33, 217206, 7, 'Unbound Worker - On hit by Work Orders - Credit the orders'),
(222539, 0, 1, 2, 61, 0, 5, 66, 1, 'Unbound Worker - Linked - Salute'),
(222539, 0, 2, 0, 61, 0, 41, 3000, 1, 'Unbound Worker - Linked - Leave with the orders');

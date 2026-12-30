-- Signs of the Struggle (90549): the three dropped weapons and three dropped shields. The use of each casts its own spell, which credits its hidden
-- objective; each of those counts one of the arms as found.
-- Places: quest_poi_points, one point for each hidden objective; heights from the navmesh.

DELETE FROM `gameobject` WHERE `guid` IN (99945405, 99945406, 99945407, 99945408, 99945409, 99945410);
INSERT INTO `gameobject` (`guid`, `id`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99945405, 554493, 5782, -3927, 21.87, 0, 0, 1, 60, 255, 1),
(99945406, 554498, 5804, -3998, 16.59, 0, 0, 1, 60, 255, 1),
(99945407, 554501, 5791, -4034, 16.59, 0, 0, 1, 60, 255, 1),
(99945408, 554505, 5859, -3892, 16.59, 0, 0, 1, 60, 255, 1),
(99945409, 554508, 5896, -3919, 16.59, 0, 0, 1, 60, 255, 1),
(99945410, 554509, 5825, -3933, 21.87, 0, 0, 1, 60, 255, 1);

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`) IN ((32, 8, 554493, 0), (32, 8, 554498, 0), (32, 8, 554501, 0), (32, 8, 554505, 0), (32, 8, 554508, 0), (32, 8, 554509, 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(32, 8, 554493, 0, 0, 47, 0, 90549, 8, 0, '', 0, 'Dropped arms: seen while Signs of the Struggle is in progress'),
(32, 8, 554498, 0, 0, 47, 0, 90549, 8, 0, '', 0, 'Dropped arms: seen while Signs of the Struggle is in progress'),
(32, 8, 554501, 0, 0, 47, 0, 90549, 8, 0, '', 0, 'Dropped arms: seen while Signs of the Struggle is in progress'),
(32, 8, 554505, 0, 0, 47, 0, 90549, 8, 0, '', 0, 'Dropped arms: seen while Signs of the Struggle is in progress'),
(32, 8, 554508, 0, 0, 47, 0, 90549, 8, 0, '', 0, 'Dropped arms: seen while Signs of the Struggle is in progress'),
(32, 8, 554509, 0, 0, 47, 0, 90549, 8, 0, '', 0, 'Dropped arms: seen while Signs of the Struggle is in progress');

INSERT INTO `quest_template_addon` (`ID`, `ScriptName`) VALUES
(90549, 'SmartQuest')
ON DUPLICATE KEY UPDATE `ScriptName`=VALUES(`ScriptName`);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((90549, 5));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `comment`) VALUES
(90549, 5, 0, 0, 48, 462407, 0, 0, 0, 33, 246356, 0, 7, 0, 'Signs of the Struggle - Arm 1 Found - Credit Arms Found'),
(90549, 5, 1, 0, 48, 462408, 0, 0, 0, 33, 246356, 0, 7, 0, 'Signs of the Struggle - Arm 2 Found - Credit Arms Found'),
(90549, 5, 2, 0, 48, 462410, 0, 0, 0, 33, 246356, 0, 7, 0, 'Signs of the Struggle - Arm 3 Found - Credit Arms Found'),
(90549, 5, 3, 0, 48, 462418, 0, 0, 0, 33, 246356, 0, 7, 0, 'Signs of the Struggle - Arm 4 Found - Credit Arms Found'),
(90549, 5, 4, 0, 48, 462419, 0, 0, 0, 33, 246356, 0, 7, 0, 'Signs of the Struggle - Arm 5 Found - Credit Arms Found'),
(90549, 5, 5, 0, 48, 462422, 0, 0, 0, 33, 246356, 0, 7, 0, 'Signs of the Struggle - Arm 6 Found - Credit Arms Found');

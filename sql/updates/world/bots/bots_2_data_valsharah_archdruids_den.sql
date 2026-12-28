-- Quest 40573: arrival credits. 99082 stands at the entrance of the Archdruid's Den; 97723 stands before Thaon Moonclaw
-- (95399). Both are invisible triggers. The place of 97723 and both radii are a reconstruction.

UPDATE `creature_template` SET `unit_flags`=33554944, `AIName`='SmartAI', `flags_extra`=128 WHERE `entry` IN (97723, 99082);

DELETE FROM `creature` WHERE `guid` IN (99572001);
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99572001, 97723, 1220, '0', 2117.5, 6066, 100, 1.6, 300);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (97723, 99082);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(97723, 0, 0, 0, 10, 1, 30, 0, 0, 1, 33, 97723, 0, 7, 0, 0, 'Player in line of sight (30 yd) - Quest credit: Thaon Moonclaw found'),
(99082, 0, 0, 0, 10, 1, 20, 0, 0, 1, 33, 99082, 0, 7, 0, 0, 'Player in line of sight (20 yd) - Quest credit: Enter The Archdruid\'s Den');

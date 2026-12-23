-- Quest 27003 'Easy Money': accepting it at Adarrah 44833 (Thistleshrub Valley) grants the
-- objective 266508 'Caravan Escorted' (the player casts spell 89694 'Kill Credit' on itself, KILL_CREDIT 44833) and teleports the player to
-- Adarrah 46873 in Uldum, where the quest is turned in. The retail camel ride (Lady Humps 46517,
-- Adarrah's Camel 46532/46546) is not scripted.

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=44833;

DELETE FROM `smart_scripts` WHERE `entryorguid`=44833 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(44833, 0, 0, 1, 19, 27003, 85, 89694, 2, 7, 0, 0, 0, 0, 'Adarrah - On Quest \'Easy Money\' Accepted - Invoker Casts \'Kill Credit\' on Self'),
(44833, 0, 1, 0, 61, 0, 62, 1, 0, 7, -10993.9, -1253, 13.2, 1.571, 'Adarrah - Linked - Teleport Invoker to Adarrah 46873 (Uldum)');

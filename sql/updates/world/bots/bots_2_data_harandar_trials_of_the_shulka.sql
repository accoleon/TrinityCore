-- Harandar, Trials of the Shul'ka: the order of the chain's quests, the Inner Guides of The Path Will Reveal Itself, the Amarakk who gives
-- Doing Is Becoming, and Morta'ka the Sundered Echo of The Final Rite. The ritual between them has its own file.
-- Sources: the quest guides' points (the guides, Amarakk, the En'liahn of the cave and Morta'ka) and order, the client's gossip option and
-- broadcast text. Estimates: heights and orientations, the 15 yd at which a guide is found, that the
-- option in the cave sends Morta'ka at the player (the guides talk and then fight), Morta'ka's level scaling and respawn time.
-- The Healing Waters of Ahl'ua (90826) has its row in the residual families file: it provides an item.
DELETE FROM `quest_template_addon` WHERE `ID` IN (90827, 90829, 90830, 90831, 90832, 90833, 90834);
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `ExclusiveGroup`) VALUES
(90827, 90824, -90826),
(90829, 90826, 0),
(90830, 90829, -90830),
(90831, 90829, -90830),
(90832, 90830, 0),
(90833, 90832, 0),
(90834, 90833, 0);

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (244890, 244891, 244892, 244893, 244894, 244896);
UPDATE `creature_template` SET `npcflag` = 1, `AIName` = 'SmartAI' WHERE `entry` = 244465;
UPDATE `creature_template` SET `faction` = 14, `AIName` = 'SmartAI' WHERE `entry` = 244463;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 4283 WHERE `Entry` IN (244463, 244465) AND `DifficultyID` = 0;

DELETE FROM `creature_queststarter` WHERE `id` = 244419 AND `quest` = 90831;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(244419, 90831);

DELETE FROM `creature` WHERE `guid` BETWEEN 99910720 AND 99910728;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `npcflag`, `spawntimesecs`) VALUES
(99910720, 244890, 2694, 15355, '0', -247.757, -1192.53, 819.2, 4.03, NULL, 300),
(99910721, 244891, 2694, 15355, '0', -424.939, -1412.14, 747.8, 1.58, NULL, 300),
(99910722, 244892, 2694, 15355, '0', -425.444, -1301.58, 703.3, 1.71, NULL, 300),
(99910723, 244893, 2694, 15355, '0', -445.635, -1158.45, 695.5, 2.31, NULL, 300),
(99910724, 244894, 2694, 15355, '0', -491.571, -1108.47, 696.8, 4.64, NULL, 300),
(99910725, 244896, 2694, 15355, '0', -500.658, -1229.64, 695.4, 2.8, NULL, 300),
(99910726, 244419, 2694, 15355, '0', -234.632, -1257.66, 855.0, 0.65, 2, 300),
(99910727, 244465, 2694, 15355, '0', -534.983, -1042.58, 696.0, 1.68, NULL, 300),
(99910728, 244463, 2694, 15355, '0', -537, -1023, 695.3, 4.8, NULL, 30);

DELETE FROM `npc_text` WHERE `ID` = 16777381;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(16777381, 1, 289895);
DELETE FROM `gossip_menu` WHERE `MenuID` = 10244465;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(10244465, 16777381, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 244465;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(244465, 10244465, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 10244465;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `Flags`) VALUES
(10244465, 134053, 0, 0, 'I''m ready when you are.', 1);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (244890, 244891, 244892, 244893, 244894, 244896, 244463, 244465);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(244890, 0, 0, 0, '', 10, 0, 100, 0, 1, 15, 1000, 1000, 1, '', 33, 244890, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Inner Guide - A player within 15 yd - Credit of quest 90830'),
(244891, 0, 0, 0, '', 10, 0, 100, 0, 1, 15, 1000, 1000, 1, '', 33, 244891, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Inner Guide - A player within 15 yd - Credit of quest 90830'),
(244892, 0, 0, 0, '', 10, 0, 100, 0, 1, 15, 1000, 1000, 1, '', 33, 244892, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Inner Guide - A player within 15 yd - Credit of quest 90830'),
(244893, 0, 0, 0, '', 10, 0, 100, 0, 1, 15, 1000, 1000, 1, '', 33, 244893, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Inner Guide - A player within 15 yd - Credit of quest 90830'),
(244894, 0, 0, 0, '', 10, 0, 100, 0, 1, 15, 1000, 1000, 1, '', 33, 244894, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Inner Guide - A player within 15 yd - Credit of quest 90830'),
(244896, 0, 0, 0, '', 10, 0, 100, 0, 1, 15, 1000, 1000, 1, '', 33, 244896, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Inner Guide - A player within 15 yd - Credit of quest 90830'),
(244465, 0, 0, 1, '', 62, 0, 100, 0, 10244465, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'En''liahn - On gossip option 0 - Close gossip'),
(244465, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 244465, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'En''liahn - On link - Credit of quest 90833'),
(244465, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 45, 1, 1, 0, 0, 0, 0, 0, NULL, 19, 244463, 60, 0, 0, NULL, 0, 0, 0, 0, 'En''liahn - On link - Sets data 1 1 on Morta''ka'),
(244463, 0, 0, 0, '', 37, 0, 100, 0, 0, 0, 0, 0, 0, '', 8, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Morta''ka - On AI initialize - Waits for the option or for an attacker'),
(244463, 0, 1, 0, '', 38, 0, 100, 0, 1, 1, 0, 0, 0, '', 49, 0, 0, 0, 0, 0, 0, 0, NULL, 21, 50, 0, 0, 0, NULL, 0, 0, 0, 0, 'Morta''ka - On data 1 1 - Attacks the nearest player');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 10244465;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 32 AND `SourceGroup` = 5 AND `SourceEntry` IN (244890, 244891, 244892, 244893, 244894, 244896, 244465);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `Comment`) VALUES
(32, 5, 244890, 0, 0, 47, 0, 90830, 8, 0, '', 0, 'Inner Guide: quest 90830 incomplete'),
(32, 5, 244891, 0, 0, 47, 0, 90830, 8, 0, '', 0, 'Inner Guide: quest 90830 incomplete'),
(32, 5, 244892, 0, 0, 47, 0, 90830, 8, 0, '', 0, 'Inner Guide: quest 90830 incomplete'),
(32, 5, 244893, 0, 0, 47, 0, 90830, 8, 0, '', 0, 'Inner Guide: quest 90830 incomplete'),
(32, 5, 244894, 0, 0, 47, 0, 90830, 8, 0, '', 0, 'Inner Guide: quest 90830 incomplete'),
(32, 5, 244896, 0, 0, 47, 0, 90830, 8, 0, '', 0, 'Inner Guide: quest 90830 incomplete'),
(15, 10244465, 0, 0, 0, 47, 0, 90833, 8, 0, '', 0, 'En''liahn shows option 0 while quest 90833 is incomplete'),
(32, 5, 244465, 0, 0, 47, 0, 90833, 10, 0, '', 0, 'En''liahn stands in the cave while quest 90833 is in the log');

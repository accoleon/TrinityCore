-- Bradensbrook quests.
-- 38644: arrival credits at the corn fields (93957), the fishing dock (93958) and the village (95906), all invisible triggers;
-- the house is checked by telling Penelope Heathrow (92734) that it is safe (menu 18638), and its invisible trigger 93956
-- gives nothing itself.
-- Jarod's Mission (38691): Jarod Shadowsong's option (menu 18406, bots_2_data_gossip_pairing.sql) starts the mission and gives
-- its credit; the ride to Black Rook Hold is not reproduced, the player rides there himself.

UPDATE `creature_template` SET `unit_flags`=33554944, `AIName`='SmartAI', `flags_extra`=128 WHERE `entry` IN (93957, 93958, 95906);

UPDATE `creature_template` SET `unit_flags`=33554944, `flags_extra`=128 WHERE `entry`=93956;

UPDATE `creature_template` SET `npcflag`=`npcflag`|1, `AIName`='SmartAI' WHERE `entry` IN (92620, 92734);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (92734);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(92734, 18638);

UPDATE `gossip_menu_option` SET `GossipOptionID`=44726 WHERE `MenuID`=18406 AND `OptionID`=0;
UPDATE `gossip_menu_option` SET `GossipOptionID`=44454 WHERE `MenuID`=18638 AND `OptionID`=0;

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=0 AND `SourceGroup` IN (18406, 18638);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `Comment`) VALUES
(15, 18406, 0, 0, 0, 47, 0, 38691, 8, 0, 'Jarod Shadowsong shows option 0 while quest 38691 is incomplete'),
(15, 18638, 0, 0, 0, 47, 0, 38644, 8, 0, 'Penelope Heathrow shows option 0 while quest 38644 is incomplete');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (92620, 92734, 93957, 93958, 95906);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `action_type`, `action_param1`, `action_param2`, `target_type`, `target_param1`, `target_param2`, `comment`) VALUES
(93957, 0, 0, 0, 10, 1, 30, 0, 0, 1, 33, 93957, 0, 7, 0, 0, 'Player in line of sight (30 yd) - Quest credit: Check the Corn Fields'),
(93958, 0, 0, 0, 10, 1, 30, 0, 0, 1, 33, 93958, 0, 7, 0, 0, 'Player in line of sight (30 yd) - Quest credit: Check the Fishing Dock'),
(95906, 0, 0, 0, 10, 1, 30, 0, 0, 1, 33, 95906, 0, 7, 0, 0, 'Player in line of sight (30 yd) - Quest credit: Return to Bradensbrook'),
(92734, 0, 0, 1, 62, 18638, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 'Penelope Heathrow - On gossip option 0 selected - Close gossip'),
(92734, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 93956, 0, 7, 0, 0, 'Penelope Heathrow - Linked - Quest credit: Check the Heathrow house'),
(92620, 0, 0, 1, 62, 18406, 0, 0, 0, 0, 72, 0, 0, 7, 0, 0, 'Jarod Shadowsong - On gossip option 0 selected - Close gossip'),
(92620, 0, 1, 0, 61, 0, 0, 0, 0, 0, 33, 92620, 0, 7, 0, 0, 'Jarod Shadowsong - Linked - Quest credit \'Jarod\'s Mission\'');

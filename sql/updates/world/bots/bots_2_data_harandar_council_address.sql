-- A talk objective counted on a credit creature: the speaker's gossip option is offered while the quest is
-- taken and not complete. Choosing it closes the gossip and gives the hidden optional credit first and the
-- required credit last, so the quest completes after both.

DELETE FROM `creature` WHERE `guid` IN (99931001);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`) VALUES
(99931001, 250363, 2694, 15355, -201.859, -211.467, 1003.01, 3.01001, 300, 0, 0);

UPDATE `creature_template` SET `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=250363;

DELETE FROM `npc_text` WHERE `ID`=16777241;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`) VALUES
(16777241, 1, 298834);

DELETE FROM `gossip_menu` WHERE `MenuID`=40350 AND `TextID`=16777241;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(40350, 16777241);

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=250363 AND `MenuID`=40350;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(250363, 40350);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=40350 AND `OptionID`=0;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `ActionMenuID`) VALUES
(40350, 135501, 0, 0, 'I am ready.', 35320, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=40350 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 40350, 0, 0, 0, 47, 0, 86890, 8, 0, '', 'Halduron Brightwing gossip option: quest taken and not complete');

DELETE FROM `smart_scripts` WHERE `entryorguid`=250363 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(250363, 0, 0, 1, 62, 40350, 0, 72, 0, 7, 'Halduron Brightwing - On gossip option selected - close gossip'),
(250363, 0, 1, 2, 61, 0, 0, 33, 240972, 7, 'Halduron Brightwing - Linked - hidden optional credit to the invoker'),
(250363, 0, 2, 0, 61, 0, 0, 33, 241742, 7, 'Halduron Brightwing - Linked - required credit to the invoker');

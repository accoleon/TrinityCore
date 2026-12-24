-- De Legend of de Hash'ey: the chieftain at the village celebration.
-- Her gossip option shows while the quest is incomplete. Picking it gives the talk credit and the hidden credit for the
-- end of the conversation; she stays for the next player. She stands at the celebration point, and the turn-in quest
-- giver stands in the building only.
-- The option shows while the quest is in the log and incomplete.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=39521 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 39521, 0, 0, 0, 47, 0, 86693, 8, 0, '', 'Zul\'jarra - show celebration option while De Legend of de Hash\'ey is incomplete');

DELETE FROM `creature` WHERE `guid`=99897200;
INSERT INTO `creature` (`guid`, `id`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`) VALUES
(99897200, 241306, 1, 4349.12, -7691.34, 182.002, 2.32967, 300);

UPDATE `creature_template` SET `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=241306;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=241306;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(241306, 39521, 66431);

DELETE FROM `gossip_menu` WHERE `MenuID`=39521;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(39521, 16777326, 66431);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=39521;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `Flags`, `VerifiedBuild`) VALUES
(39521, 134131, 0, '<Start the celebration.>', 5, 66431);

DELETE FROM `npc_text` WHERE `ID`=16777326;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(16777326, 1, 291622, 66431);

DELETE FROM `smart_scripts` WHERE `entryorguid`=241306 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(241306, 0, 0, 1, 62, 39521, 72, 0, 0, 7, 'Zul\'jarra - On gossip option select - Close gossip'),
(241306, 0, 1, 2, 61, 0, 134, 1226965, 2, 7, 'Zul\'jarra - On link - Invoker casts the talk kill credit spell'),
(241306, 0, 2, 0, 61, 0, 33, 249642, 0, 7, 'Zul\'jarra - On link - Kill credit for the end of the conversation to invoker');

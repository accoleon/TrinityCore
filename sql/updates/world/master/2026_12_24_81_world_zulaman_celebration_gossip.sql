-- De Legend of de Hash'ey: the chieftain at the village celebration.
-- Her gossip option shows while the quest is incomplete. Picking it gives the talk credit and the hidden credit for the
-- end of the conversation; she stays for the next player. She stands at the celebration point, and the turn-in quest
-- giver stands in the building only.

SET @QUEST := 86693;
SET @CHIEFTAIN := 241306;
SET @TURNIN := 249653;
SET @TURNINCGUID := 99482745;
SET @TALKCREDITSPELL := 1226965;
SET @CREDITEND := 249642;
SET @MENU := 39521;
SET @GOSSIPOPTION := 134131;
SET @OPTION := 0;
SET @NPCTEXT := 16777326;
SET @BROADCASTTEXT := 291622;
SET @CGUID := 99897200;

UPDATE `creature_template` SET `npcflag` = 1, `AIName` = 'SmartAI' WHERE `entry` = @CHIEFTAIN;

DELETE FROM `creature` WHERE `guid` = @TURNINCGUID AND `id` = @TURNIN;
DELETE FROM `creature` WHERE `guid` = @CGUID;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(@CGUID, @CHIEFTAIN, 0, '0', 0, 0, -1, 0, 1, 4349.12, -7691.34, 182.002, 2.32967, 300, 0, 0, 0, 0);

DELETE FROM `npc_text` WHERE `ID` = @NPCTEXT;
INSERT INTO `npc_text` (`ID`, `Probability0`, `BroadcastTextID0`, `VerifiedBuild`) VALUES
(@NPCTEXT, 1, @BROADCASTTEXT, 66431);

DELETE FROM `gossip_menu` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(@MENU, @NPCTEXT, 66431);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = @CHIEFTAIN;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(@CHIEFTAIN, @MENU, 66431);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(@MENU, @GOSSIPOPTION, @OPTION, 0, '<Start the celebration.>', 0, 0, 5, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 66431);

-- The option shows while the quest is in the log and incomplete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = @MENU AND `SourceEntry` = @OPTION;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, @MENU, @OPTION, 0, 0, 47, 0, @QUEST, 8, 0, '', 0, 0, 0, '', 'Zul''jarra - show celebration option while De Legend of de Hash''ey is incomplete');

DELETE FROM `smart_scripts` WHERE `entryorguid` = @CHIEFTAIN AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@CHIEFTAIN, 0, 0, 1, '', 62, 0, 100, 0, @MENU, @OPTION, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Zul''jarra - On gossip option select - Close gossip'),
(@CHIEFTAIN, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 134, @TALKCREDITSPELL, 2, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Zul''jarra - On link - Invoker casts the talk kill credit spell'),
(@CHIEFTAIN, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @CREDITEND, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Zul''jarra - On link - Kill credit for the end of the conversation to invoker');

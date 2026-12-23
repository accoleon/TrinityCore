-- Murder Row: Harbored Secrets: the dockmaster on the ship deck.
-- He stands friendly with a gossip option shown while the quest is incomplete. Picking it gives the speaking credit,
-- turns him hostile and starts his attack on the player; his loot carries the quest item. A respawn or a return home
-- after combat makes him friendly with his gossip flag again. Every player needs a kill of their own, hence the short
-- respawn time. He takes the content tuning of the quest itself, so he stands at the level of the players on it.

SET @QUEST := 90821;
SET @DOCKMASTER := 244474;
SET @CREDIT := 245289;
SET @MENU := 235938;
SET @GOSSIPOPTION := 134044;
SET @OPTION := 0;
SET @TEXT := 291693;
SET @CONTENTTUNING := 3085;
SET @HOSTILE := 14;
SET @CGUID := 99838000;

UPDATE `creature_template` SET `npcflag` = 1, `AIName` = 'SmartAI' WHERE `entry` = @DOCKMASTER;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = @CONTENTTUNING WHERE `Entry` = @DOCKMASTER AND `DifficultyID` = 0;

DELETE FROM `creature` WHERE `guid` = @CGUID;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(@CGUID, @DOCKMASTER, 0, '0', 0, 0, -1, 0, 1, 9276, -4284.93, 5.03669, 2.97984, 60, 0, 0, 0, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(@MENU, 68, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = @DOCKMASTER;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(@DOCKMASTER, @MENU, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(@MENU, @GOSSIPOPTION, @OPTION, 0, 'I''m picking up a shipment for Zaen.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

-- The option shows while the quest is in the log and incomplete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = @MENU AND `SourceEntry` = @OPTION;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, @MENU, @OPTION, 0, 0, 47, 0, @QUEST, 8, 0, '', 0, 0, 0, '', 'Tarelin - show shipment option while Murder Row: Harbored Secrets is incomplete');

DELETE FROM `creature_text` WHERE `CreatureID` = @DOCKMASTER;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(@DOCKMASTER, 0, 0, 'You really think I''m that witless? Zaen would cut my throat!', 12, 0, 100, 0, 0, 0, @TEXT, 0, 'Tarelin - shipment option picked');

DELETE FROM `smart_scripts` WHERE `entryorguid` = @DOCKMASTER AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@DOCKMASTER, 0, 0, 1, '', 62, 0, 100, 0, @MENU, @OPTION, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tarelin - On gossip option select - Close gossip'),
(@DOCKMASTER, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @CREDIT, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tarelin - On link - Kill credit to invoker'),
(@DOCKMASTER, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tarelin - On link - Say line'),
(@DOCKMASTER, 0, 3, 4, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 83, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tarelin - On link - Remove gossip flag'),
(@DOCKMASTER, 0, 4, 5, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, @HOSTILE, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tarelin - On link - Set hostile faction'),
(@DOCKMASTER, 0, 5, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 49, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tarelin - On link - Attack invoker'),
(@DOCKMASTER, 0, 6, 7, '', 25, 0, 100, 0, 0, 0, 0, 0, 0, '', 2, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tarelin - On reset - Restore faction'),
(@DOCKMASTER, 0, 7, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 81, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Tarelin - On link - Set gossip flag');

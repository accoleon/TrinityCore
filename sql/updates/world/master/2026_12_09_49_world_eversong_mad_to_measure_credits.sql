-- Mad to Measure: the five tailoring supplies in Solwin Brightstitch's shop and Gaari outside it.
-- Each supply is a friendly gossip creature whose gossip hello gives its own kill credit. The Bolt of Plush Velour
-- also gives the second fetch's credit; the quest's sequenced objectives take that one only after the Bolt of
-- Glittering Chiffon. Gaari is turned away through a gossip option shown while the quest is incomplete.

SET @QUEST := 91386;
SET @SHEARS := 249852;
SET @VELOUR := 249972;
SET @CHIFFON := 249969;
SET @SEQUINS := 249973;
SET @VELOUR_AGAIN := 250210;
SET @GAARI := 247647;
SET @MENU := 235100;
SET @OPTION := 0;
SET @CGUID := 99817100;

UPDATE `creature_template` SET `npcflag` = 1, `AIName` = 'SmartAI' WHERE `entry` IN (@SHEARS, @VELOUR, @CHIFFON, @SEQUINS, @GAARI);

DELETE FROM `creature` WHERE `guid` BETWEEN @CGUID AND @CGUID + 4;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnDifficulties`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `MovementType`, `VerifiedBuild`) VALUES
(@CGUID + 0, @SHEARS, 0, '0', 0, 0, -1, 0, 0, 8754.77, -4698.1, 26.6031, 0.242061, 300, 0, 0, 0, 0),
(@CGUID + 1, @VELOUR, 0, '0', 0, 0, -1, 0, 0, 8762.36, -4707.08, 25.2769, 5.78319, 300, 0, 0, 0, 0),
(@CGUID + 2, @CHIFFON, 0, '0', 0, 0, -1, 0, 0, 8746.74, -4701.1, 25.3528, 3.05207, 300, 0, 0, 0, 0),
(@CGUID + 3, @SEQUINS, 0, '0', 0, 0, -1, 0, 0, 8757.54, -4706.36, 26.3483, 2.68979, 300, 0, 0, 0, 0),
(@CGUID + 4, @GAARI, 0, '0', 0, 0, -1, 0, 0, 8744.25, -4702.88, 25.3109, 5.57926, 300, 0, 0, 0, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(@MENU, 68, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = @GAARI;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(@GAARI, @MENU, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(@MENU, 135588, @OPTION, 0, 'Mr. Brightstitch isn''t accepting more work right now.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

-- The option shows while the quest is in the log and incomplete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = @MENU AND `SourceEntry` = @OPTION;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, @MENU, @OPTION, 0, 0, 47, 0, @QUEST, 8, 0, '', 0, 0, 0, '', 'Gaari - show turn-away option while Mad to Measure is incomplete');

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (@SHEARS, @VELOUR, @CHIFFON, @SEQUINS, @GAARI) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@SHEARS, 0, 0, 0, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @SHEARS, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Fabric Shears - On gossip hello - Kill credit to invoker'),
(@VELOUR, 0, 0, 0, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @VELOUR, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Bolt of Plush Velour - On gossip hello - Kill credit to invoker'),
(@VELOUR, 0, 1, 0, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @VELOUR_AGAIN, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Bolt of Plush Velour - On gossip hello - Kill credit second fetch to invoker'),
(@CHIFFON, 0, 0, 0, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @CHIFFON, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Bolt of Glittering Chiffon - On gossip hello - Kill credit to invoker'),
(@SEQUINS, 0, 0, 0, '', 64, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, @SEQUINS, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Box of Suramar Sequins - On gossip hello - Kill credit to invoker'),
(@GAARI, 0, 0, 1, '', 62, 0, 100, 0, @MENU, @OPTION, 0, 0, 0, '', 33, @GAARI, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Gaari - On gossip option select - Kill credit to invoker'),
(@GAARI, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Gaari - On link - Close gossip');

-- The lantern forging at the Isle of Dorn forge. Korgran offers the gossip option that starts it while the quest is
-- incomplete and not yet started: picking it gives the talk kill credit and Korgran asks for a material. The two
-- material objects carry one script that credits the forging once the player has handed over both.

SET @QUEST := 79336;

SET @KORGRAN := 216169;
SET @CREDIT_START := 208282;
SET @OBJECTIVE_START := 446091;

SET @GOBJ_ORE := 421719;
SET @GOBJ_CORE := 421720;

SET @MENU := 216169;
SET @GOSSIPOPTION := 120605;
SET @OPTION := 0;

SET @TEXT_ORE := 254863;
SET @TEXT_CORE := 254864;

UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = @KORGRAN;

DELETE FROM `gossip_menu` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(@MENU, 68, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = @KORGRAN;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(@KORGRAN, @MENU, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(@MENU, @GOSSIPOPTION, @OPTION, 0, 'I am ready to begin!', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = @MENU AND `SourceEntry` = @OPTION;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, @MENU, @OPTION, 0, 0, 47, 0, @QUEST, 8, 0, '', 0, 0, 0, '', 'Lantern forging - quest incomplete'),
(15, @MENU, @OPTION, 0, 0, 48, 0, @OBJECTIVE_START, 0, 0, '', 0, 0, 0, '', 'Lantern forging - not yet started');

DELETE FROM `creature_text` WHERE `CreatureID` = @KORGRAN;
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `SoundPlayType`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(@KORGRAN, 0, 0, 'Would you toss me some of that ore, please?', 12, 0, 100, 0, 0, 0, 0, @TEXT_ORE, 0, 'Korgran - asks for the ore'),
(@KORGRAN, 1, 0, 'Would you please hand me a charged core?', 12, 0, 100, 0, 0, 0, 0, @TEXT_CORE, 0, 'Korgran - asks for the charged core');

DELETE FROM `smart_scripts` WHERE `entryorguid` = @KORGRAN AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@KORGRAN, 0, 0, 1, '', 62, 0, 100, 0, @MENU, @OPTION, 0, 0, 0, '', 33, @CREDIT_START, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Korgran - On gossip option select - Kill credit to invoker'),
(@KORGRAN, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Korgran - On link - Close gossip'),
(@KORGRAN, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Korgran - On link - Ask for the ore');

-- A goober that neither despawns nor takes damage immunity into account has no respawn delay, which ends its
-- per-player used state on the next update: Data11 (noDamageImmune) keeps the spawn's respawn time as that delay.
UPDATE `gameobject_template` SET `ScriptName` = 'go_isle_of_dorn_forging_material', `Data11` = 1 WHERE `entry` IN (@GOBJ_ORE, @GOBJ_CORE);

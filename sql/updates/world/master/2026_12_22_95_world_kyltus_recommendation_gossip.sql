-- Eversong Woods: How to Train Your Protege: the protege choice and the recommendation.
-- Each giver stands friendly with a gossip option shown while the quest is incomplete and the objective before it is
-- at the required progress. Picking the option gives the speaker's kill credit and closes the gossip.

SET @QUEST := 91301;

SET @INSTRUCTOR_PICK := 245192;
SET @INSTRUCTOR_SUBMIT := 245285;

SET @CREDIT_PICK := 245239;
SET @CREDIT_SUBMIT := 247266;

SET @OBJECTIVE_PICK := 462431;
SET @OBJECTIVE_SUBMIT := 462846;

SET @MENU_PICK := 245192;
SET @MENU_SUBMIT := 245285;

SET @GOSSIPOPTION_PICK := 134090;
SET @GOSSIPOPTION_SUBMIT := 134484;

SET @OPTION := 0;

UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` IN (@INSTRUCTOR_PICK, @INSTRUCTOR_SUBMIT);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (@MENU_PICK, @MENU_SUBMIT);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(@MENU_PICK, 68, 0),
(@MENU_SUBMIT, 68, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (@INSTRUCTOR_PICK, @INSTRUCTOR_SUBMIT);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(@INSTRUCTOR_PICK, @MENU_PICK, 0),
(@INSTRUCTOR_SUBMIT, @MENU_SUBMIT, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (@MENU_PICK, @MENU_SUBMIT);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(@MENU_PICK, @GOSSIPOPTION_PICK, @OPTION, 0, '<Pick the one that showed the most courage.>', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(@MENU_SUBMIT, @GOSSIPOPTION_SUBMIT, @OPTION, 0, '<Give Recommendation.>', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

-- An option shows while the quest is incomplete and the objectives stand where that step of the quest expects them.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (@MENU_PICK, @MENU_SUBMIT) AND `SourceEntry` = @OPTION;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, @MENU_PICK, @OPTION, 0, 0, 47, 0, @QUEST, 8, 0, '', 0, 0, 0, '', 'Protege choice - quest incomplete'),
(15, @MENU_PICK, @OPTION, 0, 0, 48, 0, @OBJECTIVE_PICK, 0, 0, '', 0, 0, 0, '', 'Protege choice - choice not yet made'),
(15, @MENU_SUBMIT, @OPTION, 0, 0, 47, 0, @QUEST, 8, 0, '', 0, 0, 0, '', 'Recommendation - quest incomplete'),
(15, @MENU_SUBMIT, @OPTION, 0, 0, 48, 0, @OBJECTIVE_PICK, 0, 1, '', 0, 0, 0, '', 'Recommendation - choice made'),
(15, @MENU_SUBMIT, @OPTION, 0, 0, 48, 0, @OBJECTIVE_SUBMIT, 0, 0, '', 0, 0, 0, '', 'Recommendation - not yet submitted');

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (@INSTRUCTOR_PICK, @INSTRUCTOR_SUBMIT) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@INSTRUCTOR_PICK, 0, 0, 1, '', 62, 0, 100, 0, @MENU_PICK, @OPTION, 0, 0, 0, '', 33, @CREDIT_PICK, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Protege choice - On gossip option select - Kill credit to invoker'),
(@INSTRUCTOR_PICK, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Protege choice - On link - Close gossip'),
(@INSTRUCTOR_SUBMIT, 0, 0, 1, '', 62, 0, 100, 0, @MENU_SUBMIT, @OPTION, 0, 0, 0, '', 33, @CREDIT_SUBMIT, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Recommendation - On gossip option select - Kill credit to invoker'),
(@INSTRUCTOR_SUBMIT, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Recommendation - On link - Close gossip');

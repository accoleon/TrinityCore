-- For The Love of Others (66503): Noriko the All-Remembering (183543) sends the player to the top of the crumbled tower.
-- The option credits the hidden talk-to objective on Noriko and "Talk to Noriko" (Kill Credit: Tower Teleport 190253),
-- then the player casts Tower Teleport (389456). The sequenced "Investigate the Ancient Remains" objective stays
-- locked until the hidden talk-to objective (Order 0) is complete.

SET @NORIKO := 183543;
SET @MENU := 27585;
SET @OPTION := 0;

UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = @NORIKO;

DELETE FROM `gossip_menu` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(@MENU, 68, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = @NORIKO;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(@NORIKO, @MENU, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = @MENU;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(@MENU, 54965, @OPTION, 0, 'Can you send me to the top of the tower?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

-- The option shows while For The Love of Others is in the quest log and not complete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = @MENU AND `SourceEntry` = @OPTION;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, @MENU, @OPTION, 0, 0, 47, 0, 66503, 8, 0, '', 0, 0, 0, '', 'Noriko the All-Remembering - show tower option while For The Love of Others is incomplete');

-- Tower Teleport lands on the top floor of the crumbled tower, beside the Ancient Remains.
DELETE FROM `spell_target_position` WHERE `ID` = 389456;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `VerifiedBuild`) VALUES
(389456, 0, 0, 2444, -3853.64, 357.47, 803.53, 4.076, 0);

DELETE FROM `smart_scripts` WHERE `entryorguid` = @NORIKO AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(@NORIKO, 0, 0, 1, '', 62, 0, 100, 0, @MENU, @OPTION, 0, 0, 0, '', 153, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Noriko the All-Remembering - On gossip option select - Credit talk-to objective'),
(@NORIKO, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 33, 190253, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Noriko the All-Remembering - On link - Kill credit Tower Teleport (190253)'),
(@NORIKO, 0, 2, 3, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Noriko the All-Remembering - On link - Close gossip'),
(@NORIKO, 0, 3, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 134, 389456, 2, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Noriko the All-Remembering - On link - Invoker cast Tower Teleport');

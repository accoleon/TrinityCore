-- The ritual quest and the report after it: the talk options of both quest givers, the ritual's attackers and the
-- lines spoken, so that the talk and kill objectives are credited from the world.

/* Gossip options: the ritual giver's starts its script, the reporter's runs SmartAI. */
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = '', `ScriptName` = 'npc_orweyna_seeking_truth' WHERE `entry` = 236903;
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 236716;

DELETE FROM `gossip_menu` WHERE `MenuID` IN (38606, 38595);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(38606, 16777215, 0),
(38595, 16777215, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (38606, 38595);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(38606, 132833, 0, 0, 'I''m ready when you are.', 152709, 0, 1, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 66263),
(38595, 132860, 1, 0, '<Contact Silvermoon.>', 0, 0, 1, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 66263);

DELETE FROM `creature_template_gossip` WHERE (`CreatureID` = 236903 AND `MenuID` = 38606) OR (`CreatureID` = 236716 AND `MenuID` = 38595);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(236903, 38606, 66263),
(236716, 38595, 66263);

/* Each option is shown while its quest is taken and its objective is not complete, so that it can be used again. */
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (38606, 38595);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 38606, 0, 0, 0, 47, 0, 86744, 8, 0, 0, 0, 0, '', 'Orweyna gossip: ritual quest taken'),
(15, 38606, 0, 0, 0, 48, 0, 459728, 0, 0, 0, 0, 0, '', 'Orweyna gossip: attackers not yet defeated'),
(15, 38595, 1, 0, 0, 47, 0, 86745, 8, 0, 0, 0, 0, '', 'Arator gossip: report quest taken'),
(15, 38595, 1, 0, 0, 48, 0, 459813, 0, 0, 0, 0, 0, '', 'Arator gossip: report not yet made');

DELETE FROM `creature_text` WHERE `CreatureID` IN (236903, 236716);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(236903, 0, 0, 'The rutaani... they are being driven to grow. This Light you speak of may be the cause.', 12, 0, 100, 0, 0, 0, 290329, 0, 'Orweyna - on the way to the ritual'),
(236903, 1, 0, 'This is wrong. All wrong.', 12, 0, 100, 0, 0, 0, 285232, 0, 'Orweyna - ritual starts'),
(236716, 0, 0, 'Fairbreeze is fine, for now. But this Lightbloom is teeming with creatures driven by the Light.', 12, 0, 100, 0, 0, 0, 285234, 0, 'Arator - contact 1'),
(236716, 1, 0, 'They''re killing people! I''ve never seen the Light act like this.', 12, 0, 100, 0, 0, 0, 285235, 0, 'Arator - contact 2'),
(236716, 2, 0, 'That''s not what''s happening here.', 12, 0, 100, 0, 0, 0, 285238, 0, 'Arator - contact 3');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (236903, 236716);
DELETE FROM `smart_scripts` WHERE `source_type` = 9 AND `entryorguid` = 23671600;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(236716, 0, 0, 1, '', 62, 0, 100, 0, 38595, 1, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Arator - On contact option selected - close gossip'),
(236716, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 85, 1226603, 2, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Arator - Linked - the invoker casts the report credit on itself'),
(236716, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 80, 23671600, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Arator - Linked - say the report'),
(23671600, 9, 0, 0, '', 0, 0, 100, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Arator - Report - line 1'),
(23671600, 9, 1, 0, '', 0, 0, 100, 0, 6000, 6000, 0, 0, 0, '', 1, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Arator - Report - line 2'),
(23671600, 9, 2, 0, '', 0, 0, 100, 0, 6000, 6000, 0, 0, 0, '', 1, 2, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Arator - Report - line 3');

/* The attackers are hostile and scaled like the zone's other hostile creatures. The health and damage modifiers are
   estimates. */
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` IN (240983, 240991, 240981);
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthModifier` = 0.9, `DamageModifier` = 0.1 WHERE `Entry` IN (240983, 240991) AND `DifficultyID` = 0;
UPDATE `creature_template_difficulty` SET `ContentTuningID` = 6413, `HealthModifier` = 1.2, `DamageModifier` = 0.1 WHERE `Entry` = 240981 AND `DifficultyID` = 0;

/* The permanent spawn at the ritual point would stand where each player's copy goes. */
DELETE FROM `creature` WHERE `guid` = 99482294 AND `id` = 236903;

-- The ritual quest and the report after it: the talk options of both quest givers, the ritual's attackers and the
-- lines spoken, so that the talk and kill objectives are credited from the world.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND (`SourceGroup`, `SourceEntry`) IN ((38595, 1), (38606, 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 38595, 1, 0, 0, 47, 0, 86745, 8, 0, '', 'Arator gossip: report quest taken'),
(15, 38595, 1, 0, 0, 48, 0, 459813, 0, 0, '', 'Arator gossip: report not yet made'),
(15, 38606, 0, 0, 0, 47, 0, 86744, 8, 0, '', 'Orweyna gossip: ritual quest taken'),
(15, 38606, 0, 0, 0, 48, 0, 459728, 0, 0, '', 'Orweyna gossip: attackers not yet defeated');

UPDATE `creature_template` SET `KillCredit1`=241050, `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=236716;
UPDATE `creature_template` SET `KillCredit1`=240928, `faction`=35, `npcflag`=3, `ScriptName`='npc_orweyna_seeking_truth' WHERE `entry`=236903;
UPDATE `creature_template` SET `faction`=14 WHERE `entry` IN (240981, 240983, 240991);

DELETE FROM `creature_template_difficulty` WHERE `Entry` IN (240981, 240983, 240991);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`) VALUES
(240983, 0, 6413, 11, 0.9, 0.1, 320218, 0),
(240991, 0, 6413, 11, 0.9, 0.1, 320226, 0);
INSERT INTO `creature_template_difficulty` (`Entry`, `DifficultyID`, `ContentTuningID`, `HealthScalingExpansion`, `HealthModifier`, `DamageModifier`, `CreatureDifficultyID`, `TypeFlags`, `GoldMax`, `GoldMin`, `LootID`) VALUES
(240981, 0, 6413, 11, 1.2, 0.1, 320216, 2147483720, 22878, 15252, 240981);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (236716, 236903);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(236716, 38595, 66263),
(236903, 38606, 66263);

DELETE FROM `creature_text` WHERE `CreatureID` IN (236716, 236903);
INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Probability`, `BroadcastTextId`, `comment`) VALUES
(236716, 0, 0, 'Fairbreeze is fine, for now. But this Lightbloom is teeming with creatures driven by the Light.', 12, 100, 285234, 'Arator - contact 1'),
(236716, 1, 0, 'They\'re killing people! I\'ve never seen the Light act like this.', 12, 100, 285235, 'Arator - contact 2'),
(236716, 2, 0, 'That\'s not what\'s happening here.', 12, 100, 285238, 'Arator - contact 3'),
(236903, 0, 0, 'The rutaani... they are being driven to grow. This Light you speak of may be the cause.', 12, 100, 290329, 'Orweyna - on the way to the ritual'),
(236903, 1, 0, 'This is wrong. All wrong.', 12, 100, 285232, 'Orweyna - ritual starts'),
(236903, 2, 0, 'A rutaani. Creatures from my homeland. They should not be here.', 12, 100, 285225, 'Orweyna - met at the runestone');

DELETE FROM `gossip_menu` WHERE `MenuID` IN (38595, 38606);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(38595, 16777215),
(38606, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (38595, 38606);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`, `OptionBroadcastTextID`, `Flags`, `VerifiedBuild`) VALUES
(38595, 132860, 1, '<Contact Silvermoon.>', 0, 1, 66263),
(38606, 132833, 0, 'I\'m ready when you are.', 152709, 1, 66263);

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((236716, 0), (23671600, 9));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(236716, 0, 0, 1, 62, 38595, 1, 72, 0, 0, 7, 'Arator - On contact option selected - close gossip'),
(236716, 0, 1, 2, 61, 0, 0, 85, 1226603, 2, 7, 'Arator - Linked - the invoker casts the report credit on itself'),
(236716, 0, 2, 0, 61, 0, 0, 80, 23671600, 2, 1, 'Arator - Linked - say the report'),
(23671600, 9, 0, 0, 0, 0, 0, 1, 0, 0, 1, 'Arator - Report - line 1'),
(23671600, 9, 1, 0, 0, 6000, 6000, 1, 1, 0, 1, 'Arator - Report - line 2'),
(23671600, 9, 2, 0, 0, 6000, 6000, 1, 2, 0, 1, 'Arator - Report - line 3');

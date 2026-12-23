-- Reporting for Duty: Sendrax at Wingrest Embassy offers "Lead me to Dragonheart Outpost." while the quest is
-- incomplete and her escort has not started. The option makes the player cast Reporting for Duty: it summons the
-- walking Sendrax and gives the Start Escort kill credit.
-- The summoned Sendrax follows the player and leaves after five minutes; the quest completes when Commander
-- Lethanak at the outpost sees the player.
-- The spawn sits in phase 0; the greeting text is the default gossip text.
-- The option shows while the quest is incomplete and the Start Escort credit is not yet given.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=28684 AND `SourceEntry`=0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 28684, 0, 0, 0, 47, 0, 65760, 8, 0, '', 'Sendrax - show "Lead me to Dragonheart Outpost." while Reporting for Duty is incomplete'),
(15, 28684, 0, 0, 0, 48, 0, 429426, 0, 0, '', 'Sendrax - show "Lead me to Dragonheart Outpost." while the escort has not started');

DELETE FROM `creature` WHERE `guid`=99816700;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(99816700, 193363, 2444, 13644, 3542.55, -1430.25, 92.4, 3.6);

UPDATE `creature_template` SET `faction`=35, `AIName`='SmartAI' WHERE `entry`=191807;
UPDATE `creature_template` SET `faction`=35, `npcflag`=1, `AIName`='SmartAI' WHERE `entry`=193363;

DELETE FROM `creature_template_gossip` WHERE `CreatureID`=193363;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(193363, 28684);

DELETE FROM `gossip_menu` WHERE `MenuID`=28684;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(28684, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID`=28684;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(28684, 55900, 0, 'Lead me to Dragonheart Outpost.');

DELETE FROM `smart_scripts` WHERE `entryorguid`=191807 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=193363 AND `source_type`=0 AND (`id`, `link`) IN ((0, 1), (1, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(191807, 0, 0, 1, 54, 0, 29, 2, 0, 23, 'Sendrax - On just summoned - follow the summoner'),
(191807, 0, 1, 0, 61, 0, 41, 300000, 0, 1, 'Sendrax - Linked - despawn after five minutes'),
(193363, 0, 0, 1, 62, 28684, 85, 376603, 2, 7, 'Sendrax - On gossip option 0 selected - invoker casts Reporting for Duty'),
(193363, 0, 1, 0, 61, 0, 72, 0, 0, 7, 'Sendrax - Linked - close gossip');

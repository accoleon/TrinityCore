-- Reporting for Duty (65760): Sendrax (193363) at Wingrest Embassy offers "Lead me to Dragonheart Outpost." while the
-- quest is incomplete and her escort has not started. The option makes the player cast Reporting for Duty (376603):
-- it summons the walking Sendrax (191807) and credits Kill Credit: Start Escort (193423).
-- The summoned Sendrax follows the player and leaves after five minutes; the quest completes when Commander
-- Lethanak (186584) at the outpost sees the player.
-- The spawn sits in phase 0; the greeting text is the default gossip text.

DELETE FROM `creature` WHERE `guid` = 99816700;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99816700, 193363, 2444, 13644, 0, '0', 0, 0, 0, -1, 0, 0, 3542.55, -1430.25, 92.4, 3.6, 120, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0);

UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 193363;
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 191807;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 193363;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (193363, 28684, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` = 28684;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (28684, 16777215, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` = 28684;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `ActionMenuID`, `VerifiedBuild`) VALUES
(28684, 55900, 0, 0, 'Lead me to Dragonheart Outpost.', 0, 0, 0);

-- The option while 65760 is incomplete and Kill Credit: Start Escort (objective 429426) is not yet given.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 28684 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `Comment`) VALUES
(15, 28684, 0, 0, 0, 47, 0, 65760, 8, 0, 0, 'Sendrax - show "Lead me to Dragonheart Outpost." while Reporting for Duty is incomplete'),
(15, 28684, 0, 0, 0, 48, 0, 429426, 0, 0, 0, 'Sendrax - show "Lead me to Dragonheart Outpost." while the escort has not started');

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (193363, 191807) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `comment`) VALUES
(193363, 0, 0, 1, 62, 28684, 0, 85, 376603, 2, 0, 7, 'Sendrax - On gossip option 0 selected - invoker casts Reporting for Duty'),
(193363, 0, 1, 0, 61, 0, 0, 72, 0, 0, 0, 7, 'Sendrax - Linked - close gossip'),
(191807, 0, 0, 1, 54, 0, 0, 29, 2, 0, 0, 23, 'Sendrax - On just summoned - follow the summoner'),
(191807, 0, 1, 0, 61, 0, 0, 41, 300000, 0, 0, 1, 'Sendrax - Linked - despawn after five minutes');

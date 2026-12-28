-- Blacktalon Intel 65992 (Waking Shores): spawns for Kavia 188299, Left 190563, Right 190564, Wrathion 194772, Selistra 186767,
-- gossip option 55335 / 55296 / 55298 (Kavia / Left / Right) with the credit of the NPC's own entry, and Wrathion's questender rows.
-- creature guids 99401720-99401724, gossip MenuIDs 91400-91402 (above the live maxima 99401608 / 91331 and every id in sql/updates and slice branches).
-- Sources: spawns = third-party-cores/stefalwow/sql/custom/world/World/DragonIsles/TheWakingShores/TheWakingShores_Spawns.sql lines 2759, 2827, 2907, 2774, 2775
-- (map 2444, build 67451; the sniff aura 279802 stealth is not applied); option text/ids = Zygor ZygorLevelingCommonDRAGON.lua:1624-1640;
-- wowhead npc 194772 ends 65992, 65993, 65995. Left keeps its two existing pack spawns; this is an extra spawn at the quest site.
-- Option shown while 65992 is incomplete (CONDITION_QUESTSTATE 47, mask 8).

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=0 AND `SourceGroup` IN (91400, 91401, 91402);
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceEntry`=1 AND `SourceGroup`=91401;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 91400, 0, 0, 0, 47, 0, 65992, 8, 0, '', 'Blacktalon Intel gossip: quest 65992 incomplete'),
(15, 91401, 0, 0, 0, 47, 0, 65992, 8, 0, '', 'Blacktalon Intel gossip: quest 65992 incomplete'),
(15, 91401, 1, 0, 0, 47, 0, 66780, 8, 0, '', 'Left: option 55355 while quest 66780 is incomplete'),
(15, 91401, 1, 0, 0, 48, 0, 428080, 0, 0, '', 'Left: credit 190847 not given'),
(15, 91402, 0, 0, 0, 47, 0, 65992, 8, 0, '', 'Blacktalon Intel gossip: quest 65992 incomplete');

DELETE FROM `creature` WHERE `guid` IN (99401720, 99401721, 99401722, 99401723, 99401724);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `npcflag`, `VerifiedBuild`) VALUES
(99401720, 188299, 2444, 13644, 13704, 3598.8706, -375.04688, 71.12407, 4.00032, 7200, 1, 67451),
(99401721, 190564, 2444, 13644, 13704, 3811.3274, -539.50696, 46.013386, 2.6759505, 7200, 1, 67451),
(99401722, 190563, 2444, 13644, 13704, 3836.8013, -406.09027, 57.97871, 3.636536, 7200, 1, 67451),
(99401723, 194772, 2444, 13644, 13704, 3608.112, -343.54166, 106.124756, 0.20003961, 7200, 2, 67451),
(99401724, 186767, 2444, 13644, 13704, 3610.934, -352.18228, 106.124756, 0.86331, 7200, NULL, 67451);

DELETE FROM `creature_questender` WHERE `id`=194772;
INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(194772, 65992),
(194772, 65993),
(194772, 65995);

UPDATE `creature_template` SET `faction`=35, `AIName`='SmartAI' WHERE `entry`=188299;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (188299, 190563, 190564);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`) VALUES
(188299, 91400),
(190563, 91401),
(190564, 91402);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (91400, 91401, 91402);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(91400, 68),
(91401, 68),
(91402, 68);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (91400, 91401, 91402);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(91400, 55335, 0, 'What have you observed about the djaradin?'),
(91401, 55296, 0, 'What have you observed about the djaradin?'),
(91401, 55355, 1, 'What can you tell me about Wrathion?'),
(91402, 55298, 0, 'What have you observed about the djaradin?');

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (188299, 190563, 190564);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(188299, 0, 0, 1, 62, 91400, 33, 188299, 0, 7, 'On gossip option 0 selected - credit 188299 to the invoker (65992)'),
(188299, 0, 1, 0, 61, 0, 72, 0, 0, 7, 'Linked - close gossip'),
(190563, 0, 0, 1, 62, 91401, 85, 375788, 2, 7, 'On gossip option 0 selected - invoker casts 375788 (conversation + kill credit 190563, 65992)'),
(190563, 0, 1, 0, 61, 0, 72, 0, 0, 7, 'Linked - close gossip'),
(190564, 0, 0, 1, 62, 91402, 85, 375800, 2, 7, 'On gossip option 0 selected - invoker casts 375800 (conversation + kill credit 190564, 65992)'),
(190564, 0, 1, 0, 61, 0, 72, 0, 0, 7, 'Linked - close gossip');

-- Left: option 55355 of quest 66780.
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(190563, 0, 2, 1, 62, 91401, 1, 33, 190847, 7, 'On gossip option 55355 selected - credit 190847 (66780)');

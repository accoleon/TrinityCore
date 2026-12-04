-- Blacktalon Intel 65992 (Waking Shores): spawns for Kavia 188299, Left 190563, Right 190564, Wrathion 194772, Selistra 186767,
-- gossip option 55335 / 55296 / 55298 (Kavia / Left / Right) with the credit of the NPC's own entry, and Wrathion's questender rows.
-- creature guids 99401720-99401724, gossip MenuIDs 91400-91402 (above the live maxima 99401608 / 91331 and every id in sql/updates and slice branches).
-- Sources: spawns = third-party-cores/stefalwow/sql/custom/world/World/DragonIsles/TheWakingShores/TheWakingShores_Spawns.sql lines 2759, 2827, 2907, 2774, 2775
-- (map 2444, build 67451; the sniff aura 279802 stealth is not applied); option text/ids = Zygor ZygorLevelingCommonDRAGON.lua:1624-1640;
-- wowhead npc 194772 ends 65992, 65993, 65995. Left keeps its two existing pack spawns; this is an extra spawn at the quest site.

DELETE FROM `creature` WHERE `guid` BETWEEN 99401720 AND 99401724;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99401720, 188299, 2444, 13644, 13704, '0', 0, 0, 0, -1, 0, 0, 3598.87060546875, -375.046875, 71.12406921386719, 4.000319957733154, 7200, 0, 0, NULL, 0, 1, NULL, NULL, NULL, '', NULL, 67451),
(99401721, 190564, 2444, 13644, 13704, '0', 0, 0, 0, -1, 0, 0, 3811.327392578125, -539.5069580078125, 46.01338577270508, 2.675950527191162, 7200, 0, 0, NULL, 0, 1, NULL, NULL, NULL, '', NULL, 67451),
(99401722, 190563, 2444, 13644, 13704, '0', 0, 0, 0, -1, 0, 0, 3836.80126953125, -406.09027099609375, 57.97871017456055, 3.636535882949829, 7200, 0, 0, NULL, 0, 1, NULL, NULL, NULL, '', NULL, 67451),
(99401723, 194772, 2444, 13644, 13704, '0', 0, 0, 0, -1, 0, 0, 3608.112060546875, -343.5416564941406, 106.124755859375, 0.20003961026668549, 7200, 0, 0, NULL, 0, 2, NULL, NULL, NULL, '', NULL, 67451),
(99401724, 186767, 2444, 13644, 13704, '0', 0, 0, 0, -1, 0, 0, 3610.93408203125, -352.1822814941406, 106.124755859375, 0.8633099794387817, 7200, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 67451);

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (188299, 190563, 190564);
DELETE FROM `gossip_menu` WHERE `MenuID` IN (91400, 91401, 91402);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (91400, 68, 0), (91401, 68, 0), (91402, 68, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (91400, 91401, 91402);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91400, 55335, 0, 0, 'What have you observed about the djaradin?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91401, 55296, 0, 0, 'What have you observed about the djaradin?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91402, 55298, 0, 0, 'What have you observed about the djaradin?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (188299, 190563, 190564);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (188299, 91400, 0), (190563, 91401, 0), (190564, 91402, 0);

-- Option shown while 65992 is incomplete (CONDITION_QUESTSTATE 47, mask 8).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (91400, 91401, 91402) AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 91400, 0, 0, 0, 47, 0, 65992, 8, 0, 0, 0, 0, '', 'Blacktalon Intel gossip: quest 65992 incomplete'),
(15, 91401, 0, 0, 0, 47, 0, 65992, 8, 0, 0, 0, 0, '', 'Blacktalon Intel gossip: quest 65992 incomplete'),
(15, 91402, 0, 0, 0, 47, 0, 65992, 8, 0, 0, 0, 0, '', 'Blacktalon Intel gossip: quest 65992 incomplete');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (188299, 190563, 190564);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(188299, 0, 0, 1, '', 62, 0, 100, 0, 91400, 0, 0, 0, 0, '', 33, 188299, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On gossip option 0 selected - credit 188299 to the invoker (65992)'),
(188299, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - close gossip'),
(190563, 0, 0, 1, '', 62, 0, 100, 0, 91401, 0, 0, 0, 0, '', 85, 375788, 2, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On gossip option 0 selected - invoker casts 375788 (conversation + kill credit 190563, 65992)'),
(190563, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - close gossip'),
(190564, 0, 0, 1, '', 62, 0, 100, 0, 91402, 0, 0, 0, 0, '', 85, 375800, 2, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On gossip option 0 selected - invoker casts 375800 (conversation + kill credit 190564, 65992)'),
(190564, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - close gossip');

DELETE FROM `creature_questender` WHERE `id` = 194772 AND `quest` IN (65992, 65993, 65995);
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES (194772, 65992, 0), (194772, 65993, 0), (194772, 65995, 0);

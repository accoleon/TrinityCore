-- Sendrax 193362: spawn, gossip option 55636 and the credit 193817 for 70125 (Alliance) / 69910 (Horde) "Where is Wrathion?".
-- creature guid 99401200, gossip MenuID 91100 (above the live maxima 99400893 / 90621 and every id in sql/updates and slice branches).
-- Sources: spawn = third-party-cores/stefalwow/sql/custom/world/World/DragonIsles/TheWakingShores/TheWakingShores_Spawns.sql:1630
-- (map 2444, build 67451; agrees with wowhead (76.6,33.6)); Zygor ZygorLevelingCommonDRAGON.lua:974-977 and 1266-1274
-- (`talk Sendrax##193362`, `Select "Why aren't the dragons here to meet us?" |gossip 55636`, `Inquire After the Missing Dragons |q 70125/1`);
-- wowhead npc 193362 ends 69910, 69911, 70125, 72293. No dialogue is reproduced: the credit is given on the option pick.

DELETE FROM `creature` WHERE `guid` = 99401200;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99401200, 193362, 2444, 13644, 13722, '0', 0, 0, 0, -1, 0, 0, 3581.513916015625, -1455.51220703125, 91.41146087646484375, 5.369129180908203125, 7200, 0, 0, NULL, 0, 3, NULL, NULL, NULL, '', NULL, 67451);

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 193362;

DELETE FROM `gossip_menu` WHERE `MenuID` = 91100;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (91100, 68, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 91100;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91100, 55636, 0, 0, 'Why aren''t the dragons here to meet us?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 193362;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (193362, 91100, 0);

-- Option shown while 70125 (Alliance) or 69910 (Horde) is incomplete (CONDITION_QUESTSTATE 47, mask 8 = incomplete; two ElseGroups).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 91100 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 91100, 0, 0, 0, 47, 0, 70125, 8, 0, 0, 0, 0, '', 'Sendrax gossip: quest 70125 incomplete'),
(15, 91100, 0, 0, 1, 47, 0, 69910, 8, 0, 0, 0, 0, '', 'Sendrax gossip: quest 69910 incomplete');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 193362;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(193362, 0, 0, 1, '', 62, 0, 100, 0, 91100, 0, 0, 0, 0, '', 33, 193817, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sendrax - On gossip option 0 selected - credit 193817 to the invoker (70125 / 69910)'),
(193362, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Sendrax - Linked - close gossip');

DELETE FROM `creature_questender` WHERE `id` = 193362 AND `quest` IN (70125, 69910);
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES (193362, 70125, 0), (193362, 69910, 0);

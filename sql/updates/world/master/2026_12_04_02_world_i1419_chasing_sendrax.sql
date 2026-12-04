-- Chasing Sendrax 65997 (Waking Shores): spawns Sendrax 187406 in the Ruby Life Pools ruins, gives her the gossip option 55225
-- "What is happening here?" that credits objective 427534 ("Sendrax found", Type 0 monster, ObjectID 187406), and makes her
-- the questender of 65997 (she already starts 65998, 65999, 66001).
-- creature guid 99401990, gossip MenuID 91419 (above the live maxima and every id in sql/updates).
-- Sources: spawn + addon = third-party-cores/stefalwow/sql/custom/world/World/DragonIsles/TheWakingShores/TheWakingShores_Spawns.sql
-- lines 3089 and 9719 (map 2444, area 13709, phase 0, build 67451); wowhead npc 187406 map point 55.2,24.8 (uiMap 2022);
-- option id/text and turn-in = Zygor ZygorLevelingCommonDRAGON.lua:1681-1690 (talk Sendrax, |gossip 55225, |q 65997/1 at
-- 55.18,24.96; turnin 65997 at 55.18,24.95).

DELETE FROM `creature` WHERE `guid` = 99401990;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99401990, 187406, 2444, 13644, 13709, '0', 0, 0, 0, -1, 0, 0, 4045.020751953125, 252.467010498046875, 54.35757827758789062, 0.137664124369621276, 7200, 0, 0, NULL, 0, 3, NULL, NULL, NULL, '', NULL, 67451);
DELETE FROM `creature_addon` WHERE `guid` = 99401990;
INSERT INTO `creature_addon` (`guid`, `PathId`, `mount`, `StandState`, `AnimTier`, `VisFlags`, `SheathState`, `PvPFlags`, `emote`, `aiAnimKit`, `movementAnimKit`, `meleeAnimKit`, `visibilityDistanceType`, `auras`) VALUES
(99401990, 0, 0, 0, 0, 0, 1, 0, 27, 0, 0, 0, 0, '');

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 187406;
DELETE FROM `gossip_menu` WHERE `MenuID` = 91419;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (91419, 68, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 91419;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91419, 55225, 0, 0, 'What is happening here?', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 187406;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (187406, 91419, 0);

-- Option shown while 65997 is incomplete (CONDITION_QUESTSTATE 47, mask 8).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 91419 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 91419, 0, 0, 0, 47, 0, 65997, 8, 0, 0, 0, 0, '', 'Chasing Sendrax gossip: quest 65997 incomplete');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 187406;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(187406, 0, 0, 1, '', 62, 0, 100, 0, 91419, 0, 0, 0, 0, '', 33, 187406, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On gossip option 0 selected - credit 187406 to the invoker (65997)'),
(187406, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - close gossip');

DELETE FROM `creature_questender` WHERE `id` = 187406 AND `quest` = 65997;
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES (187406, 65997, 0);

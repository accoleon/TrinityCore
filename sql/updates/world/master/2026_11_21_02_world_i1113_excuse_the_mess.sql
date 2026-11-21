-- Quest 69911 "Excuse the Mess" (Wingrest Embassy, The Waking Shores, map 2444): Ambassador Fastrasz 193393 spawn,
-- innkeeper flags and gossip with the 55674 credit 193866, the Embassy Visitor Log 378435 gossip chain with the credit
-- 193870, spawns of Alexstrasza's Welcome 378437 and the Brazier of Kinship 378438, and Sendrax 193362 as the ender.
--
-- Ids (none used in the world DB, local_sql_fixes/ or any branch's sql/updates/world/master/):
--   creature guid 99401300; gameobject guids 99401301-99401303 (above the world maxima 99401200 / 99401089);
--   gossip MenuID 91130 (Fastrasz) and 91131-91133 (Visitor Log pages; 28713 is the log template's own gossipID);
--   npc_text 906130-906134 (above the migrations' 906101-906105).
--
-- Sources, row by row:
--   creature 193393: third-party-cores/stefalwow/sql/custom/world/World/DragonIsles/TheWakingShores/TheWakingShores_Spawns.sql:1700
--     (map 2444, zone 13644, area 13722, build 67451); agrees with Zygor/RXP 76.33,35.62 (route point 3477.636,-1435.838),
--     Zygor LibRover data_inns.lua:124 and quest_poi 69911 objective 429404 (3478,-1436,93).
--   gameobject 378435 / 378437 / 378438: stefalwow TheWakingShores_OSpawns.sql:434 / 420 / 370 (position, rotation, build 67451).
--   creature_template 193393 npcflag 65537 = UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_INNKEEPER (a retail innkeeper; no
--     reference core carries a sniffed value), AIName SmartAI for the 55674 credit.
--   gossip_menu 91130 text: npc_text 906130 = broadcast_text 225041 "You have my sincerest apologies for the current
--     state of the embassy..." (the embassy innkeeper's greeting).
--   gossip_menu_option 91130/55674 "I'm a new arrival with the Dragonscale Expedition.": Zygor
--     ZygorLevelingCommonDRAGON.lua:1093-1096 (`talk Ambassador Fastrasz##193393`, `Select ... |gossip 55674`,
--     `Speak with Ambassador Fastrasz |q 69911/1`); shown while objective 429404 is at 0 (CONDITION_QUEST_OBJECTIVE_PROGRESS 48).
--   gossip_menu_option 91130/55672 "Make this inn your home." (BroadcastText 2822): GossipNPCOption DB2 row 32503
--     (GossipNpcOption 5 = Binder, GossipOptionID 55672; 55673 is row 32504 Vendor), the innkeeper menu next to 55674.
--     The vendor option is not added: 193393 has no npc_vendor rows.
--   smart_scripts 193393: gossip select 91130 option 0 -> SMART_ACTION_CALL_KILLEDMONSTER 193866 to the invoker, close
--     gossip (the Sendrax 193362 pattern of 2026_11_18_02_world_i1062_sendrax_where_is_wrathion.sql).
--   Embassy Visitor Log 378435 (type 2, gossipID 28713): Zygor ZygorLevelingCommonDRAGON.lua:1104-1110 `click Embassy
--     Visitor Log` with |gossip 55746 "<Begin filling out the form.>", 64055 (Zygor shows its author's character name
--     "Stonehead": the option is the player's own name, written here as "<Write your name.>"), 55767 "<Write today's
--     date.>", 55768 "To aid the Dragonflights"; `Sign the Embassy Visitor Log |q 69911/2`. Page texts: broadcast_text
--     225103 (the log), 225105 (name column), 225118 (arrival time), 225119 (purpose of the visit). The last option
--     credits 193870 "Kill Credit: Sign Book [DNT]" (objective 429405) by SmartGameObjectAI; the first option is shown
--     while objective 429405 is at 0.
--   Alexstrasza's Welcome 378437 / Brazier of Kinship 378438: goobers whose template spells give the credit on use with
--     no further data: Data10 382653 / 382655 "Kill Credit [DNT]" (SpellEffect 1014097 / 1014100: Effect 90
--     SPELL_EFFECT_KILL_CREDIT, MiscValue 193872 / 193871, target caster), Data23 playerCast 1.
--   creature_questender 193362 69911: quest_poi turn-in point (3582,-1456,90) = Sendrax's spawn guid 99401200;
--     Zygor/RXP turn 69911 in to Sendrax at 76.58,33.67; route compiler defect `no_ender 69911`.

DELETE FROM `creature` WHERE `guid` = 99401300;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99401300, 193393, 2444, 13644, 13722, '0', 0, 0, 0, -1, 0, 0, 3477.77001953125, -1436.0035400390625, 93.44858551025390625, 0.226643532514572143, 7200, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 67451);

DELETE FROM `gameobject` WHERE `guid` IN (99401301, 99401302, 99401303);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99401301, 378435, 2444, 13644, 13722, '0', 0, 0, 0, -1, 3478.065185546875, -1431.873291015625, 94.67111968994140625, 5.93042612075805664, 0, 0, -0.17546653747558593, 0.984485387802124023, 7200, 255, 1, '', NULL, 67451),
(99401302, 378437, 2444, 13644, 13722, '0', 0, 0, 0, -1, 3556.37841796875, -1377.41845703125, 96.7877960205078125, 1.278799891471862792, 0, 0, 0.596714019775390625, 0.802453935146331787, 7200, 255, 1, '', NULL, 67451),
(99401303, 378438, 2444, 13644, 13722, '0', 0, 0, 0, -1, 3683.62158203125, -1607.1961669921875, 62.59272003173828125, 2.186210155487060546, 0, 0, 0.888058662414550781, 0.459730148315429687, 7200, 255, 1, '', NULL, 67451);

-- Ambassador Fastrasz: innkeeper with gossip, SmartAI for the 55674 credit.
UPDATE `creature_template` SET `npcflag` = 65537, `AIName` = 'SmartAI' WHERE `entry` = 193393;

DELETE FROM `npc_text` WHERE `ID` BETWEEN 906130 AND 906134;
INSERT INTO `npc_text` (`ID`, `Probability0`, `Probability1`, `Probability2`, `Probability3`, `Probability4`, `Probability5`, `Probability6`, `Probability7`, `BroadcastTextID0`, `BroadcastTextID1`, `BroadcastTextID2`, `BroadcastTextID3`, `BroadcastTextID4`, `BroadcastTextID5`, `BroadcastTextID6`, `BroadcastTextID7`, `VerifiedBuild`) VALUES
(906130, 1, 0, 0, 0, 0, 0, 0, 0, 225041, 0, 0, 0, 0, 0, 0, 0, 0),
(906131, 1, 0, 0, 0, 0, 0, 0, 0, 225103, 0, 0, 0, 0, 0, 0, 0, 0),
(906132, 1, 0, 0, 0, 0, 0, 0, 0, 225105, 0, 0, 0, 0, 0, 0, 0, 0),
(906133, 1, 0, 0, 0, 0, 0, 0, 0, 225118, 0, 0, 0, 0, 0, 0, 0, 0),
(906134, 1, 0, 0, 0, 0, 0, 0, 0, 225119, 0, 0, 0, 0, 0, 0, 0, 0);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (91130, 28713, 91131, 91132, 91133);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(91130, 906130, 0),
(28713, 906131, 0),
(91131, 906132, 0),
(91132, 906133, 0),
(91133, 906134, 0);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (91130, 28713, 91131, 91132, 91133);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91130, 55674, 0, 0, 'I''m a new arrival with the Dragonscale Expedition.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91130, 55672, 1, 5, 'Make this inn your home.', 2822, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(28713, 55746, 0, 0, '<Begin filling out the form.>', 0, 0, 0, 91131, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91131, 64055, 0, 0, '<Write your name.>', 0, 0, 0, 91132, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91132, 55767, 0, 0, '<Write today''s date.>', 0, 0, 0, 91133, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91133, 55768, 0, 0, 'To aid the Dragonflights', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);

DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 193393;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (193393, 91130, 0);

-- 55674 while "Speak with Ambassador Fastrasz" (429404) is at 0; 55746 while "Embassy Visitor Log signed" (429405) is at 0.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND ((`SourceGroup` = 91130 AND `SourceEntry` = 0) OR (`SourceGroup` = 28713 AND `SourceEntry` = 0));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 91130, 0, 0, 0, 48, 0, 429404, 0, 0, 0, 0, 0, '', 'Ambassador Fastrasz gossip 55674: quest 69911 objective 429404 at 0'),
(15, 28713, 0, 0, 0, 48, 0, 429405, 0, 0, 0, 0, 0, '', 'Embassy Visitor Log gossip 55746: quest 69911 objective 429405 at 0');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 193393;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(193393, 0, 0, 1, '', 62, 0, 100, 0, 91130, 0, 0, 0, 0, '', 33, 193866, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ambassador Fastrasz - On gossip option 0 selected - credit 193866 to the invoker (69911)'),
(193393, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Ambassador Fastrasz - Linked - close gossip');

-- Embassy Visitor Log: the last page's option signs the log.
UPDATE `gameobject_template` SET `AIName` = 'SmartGameObjectAI' WHERE `entry` = 378435;
DELETE FROM `smart_scripts` WHERE `source_type` = 1 AND `entryorguid` = 378435;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(378435, 1, 0, 1, '', 62, 0, 100, 0, 91133, 0, 0, 0, 0, '', 33, 193870, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Embassy Visitor Log - On gossip option 0 of menu 91133 selected - credit 193870 to the invoker (69911)'),
(378435, 1, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Embassy Visitor Log - Linked - close gossip');

DELETE FROM `creature_questender` WHERE `id` = 193362 AND `quest` = 69911;
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES (193362, 69911, 0);

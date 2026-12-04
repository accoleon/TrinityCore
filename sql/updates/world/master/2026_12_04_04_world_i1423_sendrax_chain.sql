-- Waking Shores, the chain after Chasing Sendrax 65997:
-- * Library of Alexstrasza 66000: spawns its starter gameobject 377499 "On the Origin of Draconic Species" (the
--   gameobject_queststarter row already exists).
-- * Future of the Flights 65998, Red in Tooth and Claw 65999, Library of Alexstrasza 66000 turn in to Ruby Egg Guardian
--   190171 (spawned beside Sendrax 187406; it already starts A Last Hope 66001).
-- * A Last Hope 66001: spawns Sendrax 190269 at the ritual site with the gossip option 55259 "I am ready." that credits
--   objective 427620 ("Meet Sendrax by the ritual site", Type 0 monster, ObjectID 190269); it turns in to Majordomo
--   Selistra 186795, spawned at the Conservatory Outpost (her only other spawn is elsewhere in the zone).
-- * A Two for One Deal 70179 turns in to Apprentice Caretaker Zefren 194525 (who already starts it).
-- Ids: creature guids 99466423 (Sendrax 190269) and 99466424 (Majordomo Selistra 186795), gameobject guid 99466423,
-- gossip MenuID 91423 (above the live maxima and every id in sql/updates).

-- Library of Alexstrasza 66000 starter: On the Origin of Draconic Species 377499 (type 2 questgiver).
DELETE FROM `gameobject` WHERE `guid` = 99466423;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99466423, 377499, 2444, 13644, 13709, '0', 0, 0, 0, -1, 4058.6705, 250.6000, 55.0671, 0, 0, 0, 0, 1, 300, 255, 1, '', NULL, 0);

-- Sendrax 190269 at the ritual site.
DELETE FROM `creature` WHERE `guid` IN (99466423, 99466424);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99466423, 190269, 2444, 13644, 13709, '0', 0, 0, 0, -1, 0, 0, 4198.9130859375, 167.467010498046875, 51.46799468994140625, 5.427973747253417968, 7200, 0, 0, NULL, 0, 1, NULL, NULL, NULL, '', NULL, 67451),
(99466424, 186795, 2444, 13644, 14107, '0', 0, 0, 0, -1, 0, 0, 3722.475830078125, 259.6319580078125, 69.86608123779296875, 0.407067358493804931, 7200, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 67451);

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 190269;
DELETE FROM `gossip_menu` WHERE `MenuID` = 91423;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES (91423, 68, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 91423;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91423, 55259, 0, 0, 'I am ready.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` = 190269;
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES (190269, 91423, 0);

-- Option shown while 66001 is incomplete (CONDITION_QUESTSTATE 47, mask 8).
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` = 91423 AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 91423, 0, 0, 0, 47, 0, 66001, 8, 0, 0, 0, 0, '', 'A Last Hope gossip: quest 66001 incomplete');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 190269;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(190269, 0, 0, 1, '', 62, 0, 100, 0, 91423, 0, 0, 0, 0, '', 33, 190269, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On gossip option 0 selected - credit 190269 to the invoker (66001)'),
(190269, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - close gossip');

DELETE FROM `creature_questender` WHERE (`id` = 190171 AND `quest` IN (65998, 65999, 66000)) OR (`id` = 186795 AND `quest` = 66001) OR (`id` = 194525 AND `quest` = 70179);
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES
(190171, 65998, 0),
(190171, 65999, 0),
(190171, 66000, 0),
(186795, 66001, 0),
(194525, 70179, 0);

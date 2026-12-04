-- Waking Shores, For the Benefit of the Queen 66114:
-- * Majordomo Selistra 186795 offers gossip option 54941 "Take me with you to see the queen, please." while 66114 is
--   incomplete. Selecting it summons a personal Majordomo Selistra 190109 as a vehicle (Vehicle 1907, one seat 10557
--   with no VEHICLE_SEAT_FLAG_CAN_CONTROL, so the vehicle keeps its SmartAI) at the player; the player casts
--   Majordomo's Wild Ride 376478 (aura 236 CONTROL_VEHICLE on the vehicle) and the vehicle flies the client's
--   TaxiPath 8876 nodes (31 nodes, (3624, 253, 212) to (1495, -312, 335) above the Ruby Lifeshrine; the path has no
--   taxi nodes, so it is a vehicle path, not a taxi). At its last node the passenger gets the kill credit
--   191761 "Ride with Majordomo Selistra to the Ruby Lifeshrine", the ride aura is removed and the vehicle despawns.
-- * Alexstrasza the Life-Binder 187290 (no spawn before) stands at the Ruby Lifeshrine (Zygor 62.34,73.02) with gossip
--   option 107094 "<Offer the rescued egg to Queen Alexstrasza.>" crediting 197090 "Show Queen Alexstrasza the infused
--   egg"; she takes the turn-in of 66114 and starts The Mandate of the Red 66115 (her 68795 starter row exists).
-- Ids: creature guid 99466427, gossip MenuIDs 91427 / 91428, waypoint path 9142700 (above the live maxima and every
-- id in sql/updates).

-- Majordomo Selistra 186795: gossip + questgiver, the ride option.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 186795;
DELETE FROM `gossip_menu` WHERE `MenuID` IN (91427, 91428);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`, `VerifiedBuild`) VALUES
(91427, 68, 0),
(91428, 68, 0);
DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (91427, 91428);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Language`, `Flags`, `ActionMenuID`, `ActionPoiID`, `GossipNpcOptionID`, `BoxCoded`, `BoxMoney`, `BoxText`, `BoxBroadcastTextID`, `SpellID`, `OverrideIconID`, `VerifiedBuild`) VALUES
(91427, 54941, 0, 0, 'Take me with you to see the queen, please.', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0),
(91428, 107094, 0, 0, '<Offer the rescued egg to Queen Alexstrasza.>', 0, 0, 0, 0, 0, NULL, 0, 0, NULL, 0, NULL, NULL, 0);
DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (186795, 187290);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(186795, 91427, 0),
(187290, 91428, 0);

-- 54941 while 66114 is incomplete (CONDITION_QUESTSTATE 47, mask 8) and the ride credit 191761 is not yet given
-- (CONDITION_QUEST_OBJECTIVE_PROGRESS 48, objective 427086, value 0); 107094 while 66114 is incomplete.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (91427, 91428) AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 91427, 0, 0, 0, 47, 0, 66114, 8, 0, 0, 0, 0, '', 'Majordomo Selistra ride gossip: quest 66114 incomplete'),
(15, 91427, 0, 0, 0, 48, 0, 427086, 0, 0, 0, 0, 0, '', 'Majordomo Selistra ride gossip: ride credit 191761 not given'),
(15, 91428, 0, 0, 0, 47, 0, 66114, 8, 0, 0, 0, 0, '', 'Alexstrasza egg gossip: quest 66114 incomplete');

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (186795, 190109, 187290);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
-- Selistra 186795: summon the personal ride vehicle at the invoker, the invoker as summoner (flags PersonalSpawn | PreferUnit).
(186795, 0, 0, 1, '', 62, 0, 100, 0, 91427, 0, 0, 0, 0, '', 12, 190109, 3, 240000, 0, 3, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On gossip option 54941 selected - summon the ride vehicle 190109 for the invoker'),
(186795, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - close gossip'),
-- Ride vehicle 190109: seat the summoner with 376478 and fly path 9142700.
(190109, 0, 0, 1, '', 54, 0, 100, 0, 0, 0, 0, 0, 0, '', 64, 1, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On summoned - store the summoner as the rider'),
(190109, 0, 1, 2, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 60, 1, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - disable gravity'),
(190109, 0, 2, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 134, 376478, 2, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - the summoner casts Majordomo''s Wild Ride 376478 on the vehicle'),
(190109, 0, 3, 0, '', 27, 0, 100, 0, 0, 0, 0, 0, 0, '', 53, 1, 9142700, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On passenger boarded - fly to the Ruby Lifeshrine'),
(190109, 0, 4, 5, '', 58, 0, 100, 0, 30, 9142700, 0, 0, 0, '', 33, 191761, 0, 0, 0, 0, 0, 0, NULL, 12, 1, 0, 0, 0, NULL, 0, 0, 0, 0, 'On the last node 30 - credit 191761 to the rider'),
(190109, 0, 5, 6, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 28, 376478, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - remove Majordomo''s Wild Ride (the rider''s control aura on the vehicle)'),
(190109, 0, 6, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 1000, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - despawn'),
(190109, 0, 7, 0, '', 28, 0, 100, 0, 0, 0, 0, 0, 0, '', 41, 1000, 0, 0, 0, 0, 0, 0, NULL, 1, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On passenger removed - despawn'),
-- Alexstrasza 187290: the egg credit.
(187290, 0, 0, 1, '', 62, 0, 100, 0, 91428, 0, 0, 0, 0, '', 33, 197090, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'On gossip option 107094 selected - credit 197090 to the invoker (66114)'),
(187290, 0, 1, 0, '', 61, 0, 100, 0, 0, 0, 0, 0, 0, '', 72, 0, 0, 0, 0, 0, 0, 0, NULL, 7, 0, 0, 0, 0, NULL, 0, 0, 0, 0, 'Linked - close gossip');

-- 190109: the ride vehicle (one passenger seat), flying, not interactable.
UPDATE `creature_template` SET `VehicleId` = 1907, `AIName` = 'SmartAI', `ScriptName` = '', `npcflag` = 0, `unit_flags` = `unit_flags` | 0x2000000 WHERE `entry` = 190109;
DELETE FROM `vehicle_template` WHERE `creatureId` = 190109;
INSERT INTO `vehicle_template` (`creatureId`, `despawnDelayMs`, `Pitch`, `CustomFlags`) VALUES (190109, 0, NULL, 0);

-- Path 9142700: TaxiPath 8876's nodes, flown as one exact spline at 35 yd/s.
DELETE FROM `waypoint_path` WHERE `PathId` = 9142700;
INSERT INTO `waypoint_path` (`PathId`, `MoveType`, `Flags`, `Velocity`, `Comment`) VALUES
(9142700, 1, 2, 35, 'Majordomo Selistra 190109 - Majordomo''s Wild Ride to the Ruby Lifeshrine (TaxiPath 8876)');
DELETE FROM `waypoint_path_node` WHERE `PathId` = 9142700;
INSERT INTO `waypoint_path_node` (`PathId`, `NodeId`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `Delay`) VALUES
(9142700, 0, 3624.0330, 252.7465, 212.0239, NULL, 0),
(9142700, 1, 3468.1060, 238.1562, 193.8559, NULL, 0),
(9142700, 2, 3379.0105, 174.8229, 177.2525, NULL, 0),
(9142700, 3, 3279.0972, 46.7396, 147.3319, NULL, 0),
(9142700, 4, 3246.9158, -18.2569, 137.8599, NULL, 0),
(9142700, 5, 3225.1284, -77.7431, 139.1418, NULL, 0),
(9142700, 6, 3197.0278, -126.5417, 89.2455, NULL, 0),
(9142700, 7, 3161.9297, -149.1910, 56.0010, NULL, 0),
(9142700, 8, 3102.1477, -159.5243, 37.0494, NULL, 0),
(9142700, 9, 3011.3706, -150.3611, 8.9899, NULL, 0),
(9142700, 10, 2917.8142, -143.8125, 8.5699, NULL, 0),
(9142700, 11, 2795.6199, -124.4722, 11.7589, NULL, 0),
(9142700, 12, 2729.5269, -126.5469, 22.6368, NULL, 0),
(9142700, 13, 2636.1658, -121.5312, 112.9372, NULL, 0),
(9142700, 14, 2464.1580, -99.0538, 180.0696, NULL, 0),
(9142700, 15, 2350.9619, -48.8021, 228.9551, NULL, 0),
(9142700, 16, 2239.2065, 19.3194, 243.7368, NULL, 0),
(9142700, 17, 2065.2986, 142.5972, 335.5713, NULL, 0),
(9142700, 18, 1980.0555, 161.1250, 359.2809, NULL, 0),
(9142700, 19, 1889.3577, 151.3403, 353.2277, NULL, 0),
(9142700, 20, 1823.8923, 77.6285, 334.3148, NULL, 0),
(9142700, 21, 1807.4166, 55.8854, 328.0214, NULL, 0),
(9142700, 22, 1777.9358, 22.2778, 329.6000, NULL, 0),
(9142700, 23, 1757.3385, -0.6927, 333.3355, NULL, 0),
(9142700, 24, 1732.7587, -26.0382, 340.0436, NULL, 0),
(9142700, 25, 1703.2899, -64.8889, 347.3721, NULL, 0),
(9142700, 26, 1668.7396, -100.5365, 351.4726, NULL, 0),
(9142700, 27, 1630.6354, -147.4254, 353.2990, NULL, 0),
(9142700, 28, 1579.5973, -209.0208, 352.9888, NULL, 0),
(9142700, 29, 1511.8281, -297.7882, 347.1181, NULL, 0),
(9142700, 30, 1495.0695, -312.4792, 331.5000, NULL, 0);

-- Alexstrasza the Life-Binder 187290 at the Ruby Lifeshrine: gossip + questgiver.
UPDATE `creature_template` SET `npcflag` = `npcflag` | 1, `AIName` = 'SmartAI' WHERE `entry` = 187290;
DELETE FROM `creature` WHERE `guid` = 99466427;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `modelid`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curHealthPct`, `MovementType`, `npcflag`, `unit_flags`, `unit_flags2`, `unit_flags3`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(99466427, 187290, 2444, 13644, 0, '0', 0, 0, 0, -1, 0, 0, 1487.64, -319.261, 330.2, 0.75, 7200, 0, 0, NULL, 0, NULL, NULL, NULL, NULL, '', NULL, 0);

DELETE FROM `creature_questender` WHERE `id` = 187290 AND `quest` = 66114;
INSERT INTO `creature_questender` (`id`, `quest`, `VerifiedBuild`) VALUES (187290, 66114, 0);
DELETE FROM `creature_queststarter` WHERE `id` = 187290 AND `quest` = 66115;
INSERT INTO `creature_queststarter` (`id`, `quest`, `VerifiedBuild`) VALUES (187290, 66115, 0);

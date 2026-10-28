-- Quest 14212 "Sacrifices" (Gilneas, Worgen starter): ride Crowley's Horse and throw torches to round up
-- 30 Bloodfang Stalkers (objective 267253: credit 35582).
-- Source: LoA-Pandaria-Playerbots v1.0.4 release world.sql (MoP 5.4.8), ported to this schema.
-- The spell chain is this client's: clicking Crowley's Horse 44427 casts 67766 "Force Cast - Summon
-- Crowley's Horse" -> 67001 summons 35231 (SummonProperties 2976, SeatNumber: the clicker takes seat 0).
-- 35231's vehicle bar (creature_template_spell) is 67063 Throw Torch; VehicleId 463 is set by
-- 2026_10_27_04_world_gilneas_vehicles_phases.sql.

-- 44427: the source's click spell (ours, 56685 "CSA Dummy Effect 1", is a bare dummy), gated on 14212.
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry` = 44427;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`) VALUES
(44427, 67766, 2, 0);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` = 44427;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 67063;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(18, 44427, 67766, 0, 0, 9, 0, 14212, 0, 0, '', 0, 0, 0, '', 'Crowley''s Horse - spellclick only with 14212 taken'),
(13, 7, 67063, 0, 0, 31, 0, 3, 35229, 0, '', 0, 0, 0, '', 'Throw Torch - Bloodfang Stalker'),
(13, 7, 67063, 0, 1, 31, 0, 3, 51277, 0, '', 0, 0, 0, '', 'Throw Torch - 51277');

-- 35231 Crowley's Horse: on summon, summon Crowley onto the second seat and run the route.
UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` IN (35231, 35230);

DELETE FROM `waypoint_path` WHERE `PathId` = 35231;
INSERT INTO `waypoint_path` (`PathId`, `MoveType`, `Flags`, `Velocity`, `Comment`) VALUES
(35231, 1, 0, NULL, 'Crowley''s Horse - 14212 Sacrifices');

DELETE FROM `waypoint_path_node` WHERE `PathId` = 35231;
INSERT INTO `waypoint_path_node` (`PathId`, `NodeId`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`, `Delay`) VALUES
(35231, 1, -1731.11, 1657.33, 20.4903, NULL, 0),
(35231, 2, -1712.26, 1670.87, 20.6324, NULL, 0),
(35231, 3, -1700.72, 1685.12, 20.3758, NULL, 0),
(35231, 4, -1686.64, 1686.72, 20.7086, NULL, 0),
(35231, 5, -1671.13, 1672.5, 20.4866, NULL, 0),
(35231, 6, -1667.06, 1658.26, 20.4888, NULL, 0),
(35231, 7, -1664.75, 1634.22, 20.4888, NULL, 0),
(35231, 8, -1669.33, 1615.6, 20.4888, NULL, 0),
(35231, 9, -1682.95, 1599.3, 20.4854, NULL, 0),
(35231, 10, -1702.26, 1592.65, 20.4854, NULL, 0),
(35231, 11, -1728.57, 1591.32, 20.4854, NULL, 0),
(35231, 12, -1716.22, 1624.68, 20.4858, NULL, 0),
(35231, 13, -1705.6, 1647.77, 20.4885, NULL, 0),
(35231, 14, -1695.95, 1668.75, 20.6271, NULL, 0),
(35231, 15, -1679.98, 1696.54, 20.489, NULL, 0),
(35231, 16, -1656.29, 1710.24, 20.4994, NULL, 0),
(35231, 17, -1618.84, 1711.39, 22.5229, NULL, 0),
(35231, 18, -1589.21, 1710.98, 20.4851, NULL, 0),
(35231, 19, -1565.22, 1708.6, 20.4852, NULL, 0),
(35231, 20, -1553.66, 1694.52, 20.4852, NULL, 0),
(35231, 21, -1549.95, 1661.44, 20.4852, NULL, 0),
(35231, 22, -1540.47, 1637.87, 21.2308, NULL, 0),
(35231, 23, -1529.52, 1623.19, 20.4856, NULL, 0),
(35231, 24, -1502.9, 1633.84, 20.4856, NULL, 0),
(35231, 25, -1485.12, 1660.34, 20.4856, NULL, 0),
(35231, 26, -1464.95, 1661.05, 20.4856, NULL, 0),
(35231, 27, -1452.47, 1648.57, 20.4856, NULL, 0),
(35231, 28, -1456.38, 1621.7, 20.4856, NULL, 0),
(35231, 29, -1475.1, 1601.02, 20.4856, NULL, 0),
(35231, 30, -1490.21, 1590.57, 20.4859, NULL, 0),
(35231, 31, -1511.12, 1580.3, 23.5709, NULL, 0),
(35231, 32, -1532.57, 1576.8, 27.4071, NULL, 0),
(35231, 33, -1541.88, 1574.54, 29.2069, NULL, 0);

-- Ported from the source with this schema's target semantics: the two jumps use SMART_TARGET_POSITION (8)
-- for their absolute points; Crowley's "You'll never catch us" is text group 1 here (the source's 1 and 2
-- are both that line). The source's PASSENGER_BOARDED restart (id 8, "static spawn") is not taken: this
-- horse is summoned, and both events would start the route twice. id 9 is not in the source: the source
-- removes 46598 from the horse itself (a no-op on the rider) and leaves the horse, so the rider is never let
-- off; the horse despawns at the last node instead, which ejects its passengers at the route's end.
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (35231, 35230) AND `source_type` = 0;
DELETE FROM `smart_scripts` WHERE `entryorguid` IN (3523100, 3523000) AND `source_type` = 9;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `target_x`, `target_y`, `target_z`, `comment`) VALUES
(35231, 0, 0, 0, 54, 0, 0,  0, 80, 3523100, 0, 0, 1, 0, 0, 0, 0, 0, 'Crowley''s Horse - On Just Summoned - Run Script'),
(35231, 0, 2, 0, 40, 0, 1,  0, 97, 25, 10, 0,       8, 0, 0, -1712.26, 1670.87, 20.6324, 'Crowley''s Horse - On WP 1 Reached - Jump To Pos'),
(35231, 0, 3, 0, 40, 0, 5,  0,  1, 1, 0, 0,        11, 35230, 10, 0, 0, 0, 'Crowley''s Horse - On WP 5 Reached - Crowley Say Line 1'),
(35231, 0, 4, 0, 40, 0, 18, 0, 97, 25, 10, 0,       8, 0, 0, -1565.22, 1708.6, 20.4852, 'Crowley''s Horse - On WP 18 Reached - Jump To Pos'),
(35231, 0, 5, 0, 40, 0, 20, 0,  1, 1, 0, 0,        11, 35230, 10, 0, 0, 0, 'Crowley''s Horse - On WP 20 Reached - Crowley Say Line 1'),
(35231, 0, 6, 7, 40, 0, 33, 0, 28, 46598, 0, 0,     1, 0, 0, 0, 0, 0, 'Crowley''s Horse - On WP 33 Reached - Remove Ride Vehicle'),
(35231, 0, 7, 9, 61, 0, 0,  0, 41, 2000, 0, 0,     11, 35230, 10, 0, 0, 0, 'Crowley''s Horse - Linked - Despawn Crowley'),
(35231, 0, 9, 0, 61, 0, 0,  0, 41, 2500, 0, 0,      1, 0, 0, 0, 0, 0, 'Crowley''s Horse - Linked - Despawn Self (ejects the rider)'),
(3523100, 9, 0, 0, 0, 0, 1, 1,     11, 67003, 0, 0,  1, 0, 0, 0, 0, 0, 'Crowley''s Horse - Script - Cast Summon Crowley (Mounted)'),
(3523100, 9, 1, 0, 0, 0, 5000, 5000, 53, 1, 35231, 0, 1, 0, 0, 0, 0, 0, 'Crowley''s Horse - Script - Start WP Movement'),
(35230, 0, 0, 0, 54, 0, 0,  0, 80, 3523000, 0, 0, 1, 0, 0, 0, 0, 0, 'Lord Darius Crowley - On Just Summoned - Run Script'),
(3523000, 9, 0, 0, 0, 0, 1, 1,     11, 46598, 3, 0, 11, 35231, 10, 0, 0, 0, 'Lord Darius Crowley - Script - Cast Ride Vehicle Hardcoded on the horse');

-- 35229 Bloodfang Stalker: a Throw Torch hit rounds it up (credit 35582 to the thrower).
DELETE FROM `smart_scripts` WHERE `entryorguid` = 35229 AND `source_type` = 0 AND `id` = 2;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_flags`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `target_type`, `target_param1`, `target_param2`, `target_x`, `target_y`, `target_z`, `comment`) VALUES
(35229, 0, 2, 0, 8, 0, 67063, 0, 33, 35582, 0, 0, 7, 0, 0, 0, 0, 0, 'Bloodfang Stalker - On Spellhit Throw Torch - Quest Credit');

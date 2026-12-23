-- follow-up - recenter Innkeeper Jovia (creature guid 11800200, entry 239630, Silvermoon
-- City hub, subzone 16645 Wayfarer's Rest, map 0) on the owner's own standing position inside the inn.
-- The previous 332 migration (2026_10_02_05_world_silvermoon_hub_spawns.sql) placed her from an
-- in-client .gps reading; the owner states that reading does not match the character's own
-- logged-out row. Source of these four values: the live `characters` row of guid 4 'Andra'
-- (x 8456.677734, y -4920.370117, z 53.475388, orientation 1.56103) - the exact float32 the
-- database holds, same floor (delta z 0.0005) and subzone 16645, 8.37 yd from her old spot.
-- Every other row of that migration (the other 17 hub spawns, and 235787) is untouched.

DELETE FROM `creature` WHERE `guid`=11800200;
INSERT INTO `creature` (`guid`, `id`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`, `VerifiedBuild`) VALUES
(11800200, 239630, 15969, 16645, 8456.678, -4920.37, 53.475388, 1.56103, 66198);

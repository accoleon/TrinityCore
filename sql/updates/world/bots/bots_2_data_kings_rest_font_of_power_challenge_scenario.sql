-- Kings' Rest (map 1762) Mythic+: the Font of Power and the challenge scenario.
-- Font of Power (gameobject 246779, GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE): Wowhead lists no Kings' Rest point for it,
-- so it stands 9 yards inside the zone-in point (world_safe_locs 6560, -945.114 2544.25 833.052), facing into the
-- dungeon; z is the server's floor height there. It spawns on Mythic (23), where the keystone is slotted, and on
-- Mythic Keystone (8).
-- scenarios: Mythic Keystone Kings' Rest runs Scenario 1560 'Kings' Rest' (SCENARIO_TYPE_CHALLENGE_MODE): the four
-- bosses and Enemy Forces (CriteriaTree 66450).

DELETE FROM `gameobject` WHERE `guid`=99401600;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99401600, 246779, 1762, 9526, 9526, '8,23', -941, 2553, 833.0518, 1.570796, 0.7071068, 0.7071068, 7200, 255, 1);

DELETE FROM `scenarios` WHERE `map`=1762;
INSERT INTO `scenarios` (`map`, `difficulty`, `scenario_A`, `scenario_H`) VALUES
(1762, 8, 1560, 1560);

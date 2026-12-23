-- Den of Nalorakk (map 2825) Mythic+: the Font of Power.
-- Font of Power (gameobject 246779, GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE): no retail point is published for this dungeon
-- (Wowhead's object page does not list it); the reference runs' videos show the party inserting the keystone at the
-- start area beside the Instance Portal (gameobject 11000010, the zone-in point world_safe_locs 912190
-- 4410.67 -4919.94 18.71), where the challenge mode's start teleport lands it. It stands 6.5 yards from the portal towards
-- the first pack (Fetid Roach, Gulpling), facing the portal; z is the floor height there. It spawns on Mythic (23), where
-- the keystone is inserted, and on Mythic Keystone (8).

DELETE FROM `gameobject` WHERE `guid`=99282500;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation2`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99282500, 246779, 2825, 16368, 16640, '8,23', 4417, -4919.4, 17.7, 3.141593, 1, 7200, 255, 1);

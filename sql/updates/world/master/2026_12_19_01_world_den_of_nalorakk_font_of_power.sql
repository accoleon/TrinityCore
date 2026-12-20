-- Den of Nalorakk (map 2825) Mythic+: the Font of Power.
-- Font of Power (gameobject 246779, GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE): no retail point is published for this dungeon
-- (Wowhead's object page does not list it); the reference runs' videos show the party inserting the keystone at the
-- start area beside the Instance Portal (gameobject 11000010, the zone-in point world_safe_locs 912190
-- 4410.67 -4919.94 18.71), where the challenge mode's start teleport lands it. It stands 6.5 yards from the portal towards
-- the first pack (Fetid Roach, Gulpling), facing the portal; z is the floor height there. It spawns on Mythic (23), where
-- the keystone is inserted, and on Mythic Keystone (8).
SET @OGUID := 99282500;

DELETE FROM `gameobject` WHERE `guid` = @OGUID;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `PhaseGroup`, `terrainSwapMap`, `position_x`, `position_y`, `position_z`, `orientation`, `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `ScriptName`, `StringId`, `VerifiedBuild`) VALUES
(@OGUID, 246779, 2825, 16368, 16640, '8,23', 0, 0, 0, -1, 4417.0, -4919.4, 17.7, 3.141593, 0, 0, 1, 0, 7200, 255, 1, '', NULL, 0);

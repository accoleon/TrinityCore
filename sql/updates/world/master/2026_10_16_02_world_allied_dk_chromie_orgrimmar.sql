-- Item 506: the allied death knight starter's Horde quest 58903 "Defender of Azeroth" ends with
-- TALKTO Chromie (167032) in Orgrimmar (Zygor: Orgrimmar 1557.15,-4216.37), but this DB spawns
-- Chromie only in Stormwind (guid 8000063, map 0), so no Horde character could finish the quest.
-- Spawn the Orgrimmar Chromie at the guide point (z from the navmesh ground there).
SET @CGUID := 8000930;
DELETE FROM `creature` WHERE `guid`=@CGUID;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`) VALUES
(@CGUID,167032,1,1637,0,'0',0,0,0,-1,0,0,1557.15,-4216.37,54.1,2.0,120,0,0,0,0);

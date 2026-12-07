-- Khanam Matra Sarest (188068) at the green dragon camp, Ohn'ahran Plains (quest 66328 "Green Dragon Down").
-- Template row: Gerithus (guid 99030315) standing beside her at the camp.
DELETE FROM `creature` WHERE `guid` = 99467476;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`)
SELECT 99467476,188068,`map`,`zoneId`,`areaId`,`spawnDifficulties`,0,0,0,`terrainSwapMap`,0,`equipment_id`,-1121.52,1339.39,394.66,3.34972,300,0,0,`curHealthPct`,0,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,'',NULL,`VerifiedBuild` FROM `creature` WHERE `guid` = 99030315;

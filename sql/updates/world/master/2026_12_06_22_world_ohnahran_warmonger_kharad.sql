-- Warmonger Kharad (190932), the kill objective of quest 70244 "Nokhud Can Come of This": a hostile Nokhud
-- (faction 14) with one spawn in Ohn'ahran Plains, position and respawn from the reference world DB.
UPDATE `creature_template` SET `faction` = 14 WHERE `entry` = 190932;

DELETE FROM `creature` WHERE `guid` = 99467475;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99467475,190932,2444,0,0,'0',0,0,0,-1,0,0,-642.003,1053.44,409.865,1.72278,120,0,0,NULL,0,0,0,0,0,'',NULL,0);

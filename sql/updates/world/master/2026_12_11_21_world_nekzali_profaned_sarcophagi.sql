-- Nek'zali the Soulcoiler (DungeonEncounter 3470): the Profaned Sarcophagi (261542) the Restless Amani rise from.
-- x, y: the Restless Amani's Gravebound Advance (1287533) cast positions at their summon in Warcraft Logs raid finder kills
-- (12 kills, 10 distinct points within 0.1 yd on the inner ring, 52-54 yd from the Soulcoil Well), the lowest ledge.
-- z: the navigation mesh at that point. Orientation: a reconstruction (facing the well), not retail data.
DELETE FROM `creature` WHERE `guid` BETWEEN 99830001 AND 99830010;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99830001+0,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,158.43,-25.60,522.51,0.4923,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+1,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,163.50,-32.00,522.78,0.6446,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+2,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,178.76,-44.99,523.56,1.0274,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+3,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,232.51,-46.26,523.30,2.0957,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+4,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,238.62,-41.28,522.75,2.2443,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+5,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,158.44,25.52,522.42,5.7862,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+6,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,163.60,32.46,522.76,5.6251,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+7,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,178.73,45.16,523.12,5.2510,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+8,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,231.95,46.41,522.78,4.2013,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+9,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,238.51,41.50,522.71,4.0474,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0);

-- A sarcophagus is scenery: not selectable, not attackable, immune to players and creatures.
UPDATE `creature_template` SET `unit_flags` = 0x02000302 WHERE `entry` = 261542;

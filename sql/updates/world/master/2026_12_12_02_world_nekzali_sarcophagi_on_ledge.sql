-- Nek'zali the Soulcoiler (DungeonEncounter 3470): the Profaned Sarcophagi (261542) lie on the candle ledge round the
-- arena in rows, as in retail: 77 yd from the Soulcoil Well, on the ledge's flat floor (vmap 532.69), behind the steps with
-- the glowing candles that climb from the outer ledge (530.0) and in front of the wall of the upper tier, in the free
-- stretches between the stairs, 1.6 yd apart, mirrored across the arena's axis. No stair or path reaches the ledge from
-- the arena floor. A sarcophagus's long axis (model y, 6.1 yd) lies along the ledge: it faces the well. The Restless
-- Amani rise points stay the retail ones (the script's NekzaliAmaniRiseCounts).
DELETE FROM `creature` WHERE `guid` BETWEEN 99830001 AND 99830021;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99830001+0,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,241.49,68.06,532.69,4.2308,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+1,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,234.50,71.28,532.69,4.3308,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+2,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,227.22,73.78,532.69,4.4308,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+3,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,219.73,75.55,532.69,4.5308,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+4,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,194.57,75.99,532.69,4.8591,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+5,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,187.02,74.49,532.69,4.9591,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+6,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,179.66,72.24,532.69,5.0591,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+7,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,172.56,69.26,532.69,5.1591,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+8,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,145.15,47.22,532.69,5.6200,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+9,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,145.15,-47.59,532.69,0.6632,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+10,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,172.56,-69.63,532.69,1.1241,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+11,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,179.66,-72.60,532.69,1.2241,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+12,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,187.02,-74.85,532.69,1.3241,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+13,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,194.57,-76.36,532.69,1.4241,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+14,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,219.73,-75.92,532.69,1.7524,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+15,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,227.22,-74.15,532.69,1.8524,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+16,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,234.50,-71.64,532.69,1.9524,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+17,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,241.49,-68.42,532.69,2.0524,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0);

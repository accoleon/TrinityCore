-- Nek'zali the Soulcoiler (DungeonEncounter 3470): the Profaned Sarcophagi (261542) lie on the outer ledge round the
-- arena in rows, as in retail: 62 yd from the Soulcoil Well, on the ledge's flat floor (vmap 529.97 under every corner of
-- each), between the ledge's lip and its rise to the upper tier, in the free stretches between the pillars and stairs,
-- 1.6 yd apart, mirrored across the arena's axis. A sarcophagus's long axis (model y, 6.1 yd) lies along the ledge: it
-- faces the well. The Restless Amani rise points stay the retail ones (the script's NekzaliAmaniRiseCounts).
DELETE FROM `creature` WHERE `guid` BETWEEN 99830001 AND 99830021;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99830001+0,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,249.37,43.95,529.97,3.9337,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+1,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,243.57,49.01,529.97,4.0579,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+2,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,237.18,53.30,529.97,4.1821,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+3,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,216.86,60.83,529.97,4.5335,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+4,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,196.93,61.18,529.97,4.8564,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+5,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,166.39,47.66,529.97,5.4018,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+6,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,156.51,37.40,529.97,5.6320,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+7,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,152.23,31.00,529.97,5.7562,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+8,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,152.23,-31.36,529.97,0.5270,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+9,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,156.51,-37.76,529.97,0.6511,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+10,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,166.39,-48.02,529.97,0.8814,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+11,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,196.93,-61.54,529.97,1.4268,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+12,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,216.86,-61.19,529.97,1.7497,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+13,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,237.18,-53.67,529.97,2.1011,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+14,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,243.57,-49.37,529.97,2.2253,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830001+15,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,249.37,-44.32,529.97,2.3495,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0);

-- Khasar's Cage (376278) and Baba's Cage (376475) free the hounds for A Centaur's Best Friend (65955);
-- the five Bakar Cages (376173) are the Release the Hounds objective of the following quest (65954).
-- The sniffed spawns sit in per-area phases, so they spawn in phase 0.
DELETE FROM `gameobject` WHERE `guid` BETWEEN 99470165 AND 99470171;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99470165,376278,2444,0,0,'0',0,0,0,-1,-129.007,721.061,366.914,4.40214,0.00249529,0.0391731,-0.806796,0.589525,7200,255,1,'',NULL,0),
(99470166,376475,2444,0,0,'0',0,0,0,-1,-215.474,503.137,352.274,0.792021,0.0444255,0.023942,0.385019,0.921528,7200,255,1,'',NULL,0),
(99470167,376173,2444,0,0,'0',0,0,0,-1,-104.759,591.137,358.92,2.49734,-0.00473452,0.0531368,0.946883,0.317122,7200,255,1,'',NULL,0),
(99470168,376173,2444,0,0,'0',0,0,0,-1,-121.642,580.299,358.766,1.44421,-0.00205278,-0.0632982,0.658132,0.750235,7200,255,1,'',NULL,0),
(99470169,376173,2444,0,0,'0',0,0,0,-1,-79.1059,674.755,361.966,3.9649,-0.00874424,-0.00767612,-0.916382,0.400136,7200,255,1,'',NULL,0),
(99470170,376173,2444,0,0,'0',0,0,0,-1,-76.592,650.436,361.472,3.10424,-0.0113564,-0.0344896,0.999173,0.0182894,7200,255,1,'',NULL,0),
(99470171,376173,2444,0,0,'0',0,0,0,-1,-178.476,663.932,362.748,1.71974,0,0,0.757758,0.652535,7200,255,1,'',NULL,0);

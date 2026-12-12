-- Nek'zali the Soulcoiler (DungeonEncounter 3470): the Profaned Sarcophagi (261542) lie on the low candle shelf of the
-- arena, the step between the arena floor (522.1) and the terrace (530.0), as in retail: three to each of the four
-- diagonal walls (south-east, north-east, south-west, north-west), laid straight along the wall between its candles, the
-- stair walls and the entrance holding none. Each wall's shelf edge is a straight line fitted to the navigation heights
-- (the 526 yd contour); a sarcophagus stands 1.4 yd behind it at 528.0, its long axis (model y) along the wall, facing
-- the well. The south-east wall's three places are mirrored across the arena's axes onto the other three walls.
DELETE FROM `creature` WHERE `guid` BETWEEN 99830001 AND 99830040;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99830001+0,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,177.24,-46.87,528.00,0.8891,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-east
(99830001+1,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,163.22,-35.49,528.00,0.8891,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-east
(99830001+2,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,158.36,-31.55,528.00,0.8891,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-east
(99830001+3,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,235.04,-47.67,528.00,2.2407,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- north-east
(99830001+4,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,249.20,-36.46,528.00,2.2407,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- north-east
(99830001+5,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,254.10,-32.58,528.00,2.2407,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- north-east
(99830001+6,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,176.93,46.90,528.00,5.3875,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-west
(99830001+7,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,162.83,35.61,528.00,5.3875,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-west
(99830001+8,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,157.95,31.70,528.00,5.3875,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-west
(99830001+9,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,235.35,47.71,528.00,4.0488,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- north-west
(99830001+10,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,249.57,36.58,528.00,4.0488,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- north-west
(99830001+11,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,254.50,32.74,528.00,4.0488,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0); -- north-west

-- Nek'zali the Soulcoiler (DungeonEncounter 3470): the Profaned Sarcophagi (261542) on the outer ledge round the arena.
-- x, y: the Restless Amani's Gravebound Advance (1287533) cast positions at their summon in Warcraft Logs raid finder kills
-- (12 kills: 50 of 90 rises from these 11 points, 71-77 yd from the Soulcoil Well); the y = -43.80 mirror of (141.88, 43.80)
-- was never logged and has no sarcophagus. The outer ledge stands about 8 yd above the arena floor; a Restless Amani
-- that rises here drops to the floor before it walks to the well.
-- z: the collision surface the sarcophagus stands on (.bots walkprobe, vmap from 6 yd above): the navigation mesh's z lies
-- up to 0.8 yd below it there, and a Restless Amani summoned below the surface fell to z 0. Orientation: a reconstruction (facing the well), not retail data.
DELETE FROM `creature` WHERE `guid` BETWEEN 99830011 AND 99830021;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99830011+0,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,149.18,-49.46,532.66,0.7160,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830011+1,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,196.58,-74.79,532.60,1.4475,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830011+2,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,214.59,-75.27,532.69,1.6870,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830011+3,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,222.53,-75.34,532.69,1.7895,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830011+4,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,247.14,-63.02,532.68,2.1524,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830011+5,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,148.96,49.45,532.66,5.5656,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830011+6,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,198.34,70.81,529.97,4.8174,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830011+7,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,213.49,70.81,529.97,4.6048,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830011+8,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,219.17,69.98,529.97,4.5244,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830011+9,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,244.62,60.48,529.97,4.1434,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0),
(99830011+10,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,141.88,43.80,532.66,5.6807,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0);

-- Nek'zali the Soulcoiler (DungeonEncounter 3470): the Profaned Sarcophagi (261542) lie on the low candle shelf of the
-- arena, the step between the arena floor (522.1) and the terrace (530.0), as in retail: three to each of the four
-- diagonal walls (south-east, north-east, south-west, north-west), laid straight along the wall in the gaps between its
-- candles and its broken sarcophagus; the stair walls and the entrance hold none. Each wall's shelf edge is a straight
-- line fitted to the navigation heights (the 526 yd contour); a sarcophagus stands on that line at 526.3, its long axis
-- (model y) along the wall, facing the well. The east and west walls mirror each other across the arena's axis; the
-- north walls' shelves are shorter, so their third sarcophagus fills the candle gap next to the first.
-- The shelf has no collision in the client: a sarcophagus with gravity drops through it to the floor below, so it is
-- sessile (rooted, gravity off) and keeps its spawn height.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = `StaticFlags1` | 0x00000100 WHERE `Entry` = 261542;
DELETE FROM `creature` WHERE `guid` BETWEEN 99830001 AND 99830040;
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99830001+0,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,178.12,-45.78,526.30,0.8891,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-east
(99830001+1,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,162.98,-33.49,526.30,0.8891,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-east
(99830001+2,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,155.45,-27.38,526.30,0.8891,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-east
(99830001+3,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,234.17,-46.57,526.30,2.2407,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- north-east
(99830001+4,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,239.89,-42.04,526.30,2.2407,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- north-east
(99830001+5,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,249.46,-34.47,526.30,2.2407,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- north-east
(99830001+6,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,177.80,45.81,526.30,5.3875,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-west
(99830001+7,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,162.58,33.62,526.30,5.3875,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-west
(99830001+8,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,155.01,27.56,526.30,5.3875,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- south-west
(99830001+9,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,234.49,46.61,526.30,4.0488,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- north-west
(99830001+10,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,240.24,42.11,526.30,4.0488,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0), -- north-west
(99830001+11,261542,3004,0,0,'14,15,16,17',0,0,0,-1,0,0,249.85,34.59,526.30,4.0488,604800,0,0,100,0,NULL,NULL,NULL,NULL,'','',0); -- north-west

-- 14222 Last Stand: the 7 missing Northgate Rebel 41015 spawns in Light's Dawn Cathedral (map 654, phase 179).
-- Wowhead npc=41015 lists 12 spawns on UiMap 202 (-> map 654 via UiMapAssignment 40527); the 5 spawns we have
-- (377429/377437/377441/377442/377443) match 5 of them within ~1 yd. The 7 below are the rest, world (x,y) from
-- the Wowhead map, z = the cathedral floor the existing rebels stand on (29.3); each point is on the map 654
-- navmesh with a corridor to the 14222 guide point (-1563.2,1553.5) (dev-tools/nav-links --routes).
-- Every other column copies the existing 41015 rows (phase 179, spawntimesecs 120, MovementType 0, equipment 1,
-- addon sheath state 1); orientation faces the stalkers at the guide point. The rebels' SmartAI (attack the
-- closest Frenzied Stalker 35627 within 40 yd) holds the stalkers the player picks off.
DELETE `ca` FROM `creature_addon` `ca` JOIN `creature` `c` ON `c`.`guid`=`ca`.`guid`
  WHERE `c`.`id`=41015 AND `c`.`map`=654 AND `c`.`guid` NOT IN (377429,377437,377441,377442,377443);
DELETE FROM `creature` WHERE `id`=41015 AND `map`=654 AND `guid` NOT IN (377429,377437,377441,377442,377443);

SET @CGUID := (SELECT MAX(`guid`)+1 FROM `creature`);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`curHealthPct`,`MovementType`,`npcflag`,`unit_flags`,`unit_flags2`,`unit_flags3`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(@CGUID+0,41015,654,4755,4761,'0',0,179,0,-1,0,1,-1586.5,1534.8,29.33,0.6763,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,25383),
(@CGUID+1,41015,654,4755,4761,'0',0,179,0,-1,0,1,-1588.9,1531.2,29.33,0.7147,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,25383),
(@CGUID+2,41015,654,4755,4761,'0',0,179,0,-1,0,1,-1604.3,1524.1,29.33,0.6209,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,25383),
(@CGUID+3,41015,654,4755,4761,'0',0,179,0,-1,0,1,-1579.4,1522.3,29.33,1.0919,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,25383),
(@CGUID+4,41015,654,4755,4761,'0',0,179,0,-1,0,1,-1593.6,1518.8,29.33,0.8514,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,25383),
(@CGUID+5,41015,654,4755,4761,'0',0,179,0,-1,0,1,-1584.7,1510.8,29.33,1.1043,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,25383),
(@CGUID+6,41015,654,4755,4761,'0',0,179,0,-1,0,1,-1592.4,1509.9,29.33,0.9807,120,0,0,NULL,0,NULL,NULL,NULL,NULL,'',NULL,25383);

INSERT INTO `creature_addon` (`guid`,`PathId`,`mount`,`MountCreatureID`,`StandState`,`AnimTier`,`VisFlags`,`SheathState`,`PvPFlags`,`emote`,`aiAnimKit`,`movementAnimKit`,`meleeAnimKit`,`visibilityDistanceType`,`auras`) VALUES
(@CGUID+0,0,0,0,0,0,0,1,0,0,0,0,0,0,''),
(@CGUID+1,0,0,0,0,0,0,1,0,0,0,0,0,0,''),
(@CGUID+2,0,0,0,0,0,0,1,0,0,0,0,0,0,''),
(@CGUID+3,0,0,0,0,0,0,1,0,0,0,0,0,0,''),
(@CGUID+4,0,0,0,0,0,0,1,0,0,0,0,0,0,''),
(@CGUID+5,0,0,0,0,0,0,1,0,0,0,0,0,0,''),
(@CGUID+6,0,0,0,0,0,0,1,0,0,0,0,0,0,'');

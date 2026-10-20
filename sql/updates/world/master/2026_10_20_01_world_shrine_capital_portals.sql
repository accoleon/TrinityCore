-- item 704: Vale of Eternal Blossoms shrine capital portals (map 870).
-- Seven Stars -> Stormwind (template 215119), Two Moons -> Orgrimmar (template 215127).
DELETE FROM `gameobject` WHERE `guid` IN (70004601, 70004602);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(70004601,215119,870,5840,6142,'0',0,0,0,-1,826.67,176.67,503.5,0,0,0,0,1,300,255,1,'',NULL,0),
(70004602,215127,870,5840,6141,'0',0,0,0,-1,1730.00,879.17,487.1,0,0,0,0,1,300,255,1,'',NULL,0);

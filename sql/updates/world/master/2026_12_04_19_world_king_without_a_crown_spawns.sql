-- King Without a Crown (66528), The Waking Shores: the three GAMEOBJECT objectives 429719 (379001), 429720 (378979)
-- and 429721 (378998) are GOOBER templates (Data1 = quest) that this tree spawns nowhere, so the quest cannot complete.
-- The spawns come from the LoreWalker TDB (gameobject 710000000965, 710000000964, 710000000959): map 2444,
-- zone 13644, area 13733, phase 0, positions and rotations as in the source rows.
--
-- Adapted, not copied:
--   the guids are 99466466-99466468, the next free block after the one earlier migrations reserve;
--   spawntimesecs is 120 (inferred: the source has 7200; the objects are shared by every player on the quest);
--   VerifiedBuild 0.

DELETE FROM `gameobject` WHERE `guid` BETWEEN 99466466 AND 99466468;
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`ScriptName`,`StringId`,`VerifiedBuild`) VALUES
(99466466,379001,2444,13644,13733,'0',0,0,0,-1,906.51,1532.74,48.3702,0.844154,-0.598156,0.377105,0.598156,0.377108,120,255,1,'',NULL,0),
(99466467,378979,2444,13644,13733,'0',0,0,0,-1,928.316,1558.33,45.4677,0,0,-0.173648,0,0.984808,120,255,1,'',NULL,0),
(99466468,378998,2444,13644,13733,'0',0,0,0,-1,901.599,1511.99,43.18,0.0829662,-0.0252466,0.608237,0.0329018,0.792671,120,255,1,'',NULL,0);
